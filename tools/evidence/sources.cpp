// mg_evidence sources check (MG-1017, F36); see sources.h. The rules below follow
// scripts/experiments/citations.py line by line (the equivalence test evidence.r8_sources_equivalence compares the two
// on the MG-663 planted roots); the counting rule is data (rule-v1.json), never code from the paper folder.
#include "sources.h"

#include "canonjson.h"
#include "files.h"
#include "proc.h"
#include "sources_rule_v1.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <map>
#include <optional>
#include <regex>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace mgevidence {

namespace {

using mg::Json;

constexpr int kExitParse = 4;  // citations.py EXIT_PARSE
constexpr const char* kSchema = "mg.r8.sources_check/1";
constexpr const char* kRuleSchema = "mg.r8.sources_rule/1";
constexpr const char* kArxivDoi = "10.48550/arxiv.";
const char* const kRequired[] = {"sources.json", "SOURCES.md", "bibliography.bib", "manuscript.md"};

// ------------------------------------------------------------------------------------------------ Python-like helpers
std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

bool isSpace(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f'; }

std::string strip(std::string_view s) {
    std::size_t b = 0, e = s.size();
    while (b < e && isSpace(s[b])) ++b;
    while (e > b && isSpace(s[e - 1])) --e;
    return std::string(s.substr(b, e - b));
}

std::string rstripChars(std::string s, std::string_view chars) {
    while (!s.empty() && chars.find(s.back()) != std::string_view::npos) s.pop_back();
    return s;
}

bool startsWith(std::string_view s, std::string_view p) { return s.substr(0, p.size()) == p; }

bool truthy(const Json& v) {
    switch (v.type()) {
        case Json::Type::Null: return false;
        case Json::Type::Bool: return v.asBool();
        case Json::Type::Int: return v.asInt() != 0;
        case Json::Type::Double: return v.asDouble() != 0.0;
        case Json::Type::String: return !v.asString().empty();
        case Json::Type::Array: return !v.asArray().empty();
        case Json::Type::Object: return !v.asObject().empty();
    }
    return false;
}

// str(value) as Python prints it for the scalar values the register holds.
std::string pystr(const Json& v) {
    switch (v.type()) {
        case Json::Type::Null: return "None";
        case Json::Type::Bool: return v.asBool() ? "True" : "False";
        case Json::Type::Int: return std::to_string(v.asInt());
        case Json::Type::Double: return pyFloatRepr(v.asDouble());
        case Json::Type::String: return v.asString();
        default: return dumps(v, Form::Spaced);
    }
}

// `x or ""` for a value used as text: falsy values give "", strings themselves, others their str().
std::string textOr(const Json& v) { return truthy(v) ? pystr(v) : std::string(); }

const Json& get(const Json& d, std::string_view key) {
    static const Json null;
    return d.isObject() ? d[key] : null;
}

// Python ==, for the numbers the summary records (an int, a float of the same value, a bool as 0/1).
bool pyEq(const Json& a, const Json& b) {
    auto num = [](const Json& v) -> std::optional<double> {
        if (v.isBool()) return v.asBool() ? 1.0 : 0.0;
        if (v.isNumber()) return v.asDouble();
        return std::nullopt;
    };
    const auto x = num(a), y = num(b);
    if (x && y) return *x == *y;
    return a == b;
}

// str.splitlines() line boundaries: \n, \r\n, \r, \v, \f, \x1c-\x1e, U+0085, U+2028, U+2029.
std::vector<std::string> splitLines(std::string_view t) {
    std::vector<std::string> out;
    std::string cur;
    for (std::size_t i = 0; i < t.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(t[i]);
        std::size_t skip = 0;
        if (c == '\r') skip = (i + 1 < t.size() && t[i + 1] == '\n') ? 2 : 1;
        else if (c == '\n' || c == 0x0b || c == 0x0c || c == 0x1c || c == 0x1d || c == 0x1e) skip = 1;
        else if (c == 0xc2 && i + 1 < t.size() && static_cast<unsigned char>(t[i + 1]) == 0x85) skip = 2;
        else if (c == 0xe2 && i + 2 < t.size() && static_cast<unsigned char>(t[i + 1]) == 0x80 &&
                 (static_cast<unsigned char>(t[i + 2]) == 0xa8 || static_cast<unsigned char>(t[i + 2]) == 0xa9))
            skip = 3;
        if (skip) {
            out.push_back(cur);
            cur.clear();
            i += skip - 1;
        } else {
            cur += t[i];
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

bool validUtf8(std::string_view s) {
    std::size_t i = 0;
    while (i < s.size()) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        std::size_t n = 0;
        std::uint32_t cp = 0;
        if (c < 0x80) { ++i; continue; }
        if ((c & 0xe0) == 0xc0) { n = 1; cp = c & 0x1fu; }
        else if ((c & 0xf0) == 0xe0) { n = 2; cp = c & 0x0fu; }
        else if ((c & 0xf8) == 0xf0) { n = 3; cp = c & 0x07u; }
        else return false;
        for (std::size_t k = 1; k <= n; ++k) {
            if (i + k >= s.size()) return false;
            const unsigned char d = static_cast<unsigned char>(s[i + k]);
            if ((d & 0xc0) != 0x80) return false;
            cp = (cp << 6) | (d & 0x3fu);
        }
        if ((n == 1 && cp < 0x80) || (n == 2 && cp < 0x800) || (n == 3 && (cp < 0x10000 || cp > 0x10ffff)) ||
            (cp >= 0xd800 && cp <= 0xdfff))
            return false;
        i += n + 1;
    }
    return true;
}

// ------------------------------------------------------------------------------------------------------------ rule
struct Rule {
    int version = 0;
    std::string source;  // embedded | file
    std::string sha256;
    std::string identityPrefix, locatorPrefix, findingPrefix, verdict, linkAccess;
    std::map<std::string, std::string> verdictMap;
    std::int64_t revisionGate = 3;

    std::string normKey(const Json& k) const { return lower(strip(textOr(k))); }

    // integrate.py countable(r): str(r.get(field, "")).lower() prefixes and the exact verdict.
    bool countable(const Json* r) const {
        if (!r || !truthy(*r)) return false;
        auto field = [&](const char* name) { return r->contains(name) ? lower(pystr((*r)[name])) : std::string(); };
        return startsWith(field("identity"), identityPrefix) && startsWith(field("locator_checked"), locatorPrefix) &&
               startsWith(field("finding_accurate"), findingPrefix) && field("verdict") == verdict;
    }

    // integrate.py review_order(path): round numbers padded to 4 digits so round10 sorts after round9.
    static std::string reviewOrder(std::string p) {
        std::replace(p.begin(), p.end(), '\\', '/');
        std::string out;
        std::size_t i = 0;
        while (i < p.size()) {
            if (p.compare(i, 5, "round") == 0 && i + 5 < p.size() && std::isdigit(static_cast<unsigned char>(p[i + 5]))) {
                std::size_t j = i + 5;
                while (j < p.size() && std::isdigit(static_cast<unsigned char>(p[j]))) ++j;
                std::string digits = p.substr(i + 5, j - i - 5);
                digits.erase(0, std::min(digits.find_first_not_of('0'), digits.size() - 1));
                if (digits.size() < 4) digits.insert(0, 4 - digits.size(), '0');
                out += "round" + digits;
                i = j;
            } else {
                out += p[i++];
            }
        }
        return out;
    }
};

[[noreturn]] void ruleError(const std::string& msg) { throw EvidenceError(kExitParse, "sources.parse.rule", msg); }

Rule parseRule(const std::string& bytes, const std::string& source, const std::string& name) {
    std::string err;
    const auto doc = parseJson(bytes, &err);
    if (!doc || !doc->isObject()) ruleError("rule file " + name + " is not a JSON object" + (err.empty() ? "" : ": " + err));
    const Json& d = *doc;
    if (d["schema"].asString() != kRuleSchema) ruleError("rule file " + name + " has no schema " + kRuleSchema);
    if (!d["version"].isInt() || d["version"].asInt() < 1) ruleError("rule file " + name + " has no integer version >= 1");
    Rule r;
    r.version = static_cast<int>(d["version"].asInt());
    r.source = source;
    r.sha256 = sha256(bytes);
    const Json& c = d["countable"];
    auto str = [&](const Json& v, const char* what) {
        if (!v.isString()) ruleError("rule file " + name + " has no string " + what);
        return v.asString();
    };
    r.identityPrefix = lower(str(c["identity_prefix"], "countable.identity_prefix"));
    r.locatorPrefix = lower(str(c["locator_checked_prefix"], "countable.locator_checked_prefix"));
    r.findingPrefix = lower(str(c["finding_accurate_prefix"], "countable.finding_accurate_prefix"));
    r.verdict = lower(str(c["verdict"], "countable.verdict"));
    r.linkAccess = str(c["link_access"], "countable.link_access");
    if (str(d["norm_key"], "norm_key") != "trim-lower") ruleError("rule file " + name + ": norm_key must be trim-lower");
    if (str(d["review_order"], "review_order") != "round-numeric")
        ruleError("rule file " + name + ": review_order must be round-numeric");
    if (!d["verdict_map"].isObject()) ruleError("rule file " + name + " has no verdict_map object");
    for (const auto& [k, v] : d["verdict_map"].asObject()) r.verdictMap[k] = str(v, "verdict_map value");
    if (!d["provenance_revision_gate"].isInt()) ruleError("rule file " + name + " has no integer provenance_revision_gate");
    r.revisionGate = d["provenance_revision_gate"].asInt();
    return r;
}

// ---------------------------------------------------------------------------------------------------------- inputs
// Read-only access to the paper folder; remembers the sha256 of every file read (paths relative to the folder).
// MG-1116 (F43-D2): with a paper pin (--paper-pins FILE) the files are read from the git objects
// `<commit>:<path>/<rel>` under --root instead of a folder; each read file must have a pinned sha256 and match it.
struct PaperPin {
    fs::path root;
    std::string commit, path;
    std::map<std::string, std::string> sha;  // rel -> pinned sha256
    std::set<std::string> tree;              // every file under <commit>:<path>, relative
};

EvidenceError pinError(const std::string& m) {
    return EvidenceError(kExitValidation, "sources.validation.pin", "paper pin: " + m);
}

struct Inputs {
    fs::path paper;
    std::map<std::string, std::string> read;
    std::optional<PaperPin> pin;

    fs::path path(const std::string& rel) const { return paper / pathFromUtf8(rel); }
    bool exists(const std::string& rel) const {
        if (pin) return pin->tree.count(rel) > 0;
        std::error_code ec;
        return fs::is_regular_file(path(rel), ec);
    }
    // File names (not paths) directly under the relative folder `dir`.
    std::vector<std::string> list(const std::string& dir) const {
        std::vector<std::string> names;
        if (pin) {
            for (const auto& f : pin->tree)
                if (startsWith(f, dir + "/") && f.find('/', dir.size() + 1) == std::string::npos)
                    names.push_back(f.substr(dir.size() + 1));
            return names;
        }
        std::error_code ec;
        const fs::path d = path(dir);
        if (fs::is_directory(d, ec))
            for (const auto& e : fs::directory_iterator(d, ec))
                if (e.is_regular_file(ec)) names.push_back(pathToUtf8(e.path().filename()));
        return names;
    }
    std::optional<std::string> bytes(const std::string& rel) const {
        if (!pin) return readBytes(path(rel));
        const auto want = pin->sha.find(rel);
        if (want == pin->sha.end()) throw pinError(rel + " has no pinned sha256 (" + pin->commit + ":" + pin->path + ")");
        const ProcResult r = runGit(pin->root, {"show", pin->commit + ":" + pin->path + "/" + rel});
        if (r.rc != 0) throw pinError(pin->commit + ":" + pin->path + "/" + rel + " is not in the repository at " +
                                      pathToUtf8(pin->root));
        if (sha256(r.out) != want->second)
            throw pinError(rel + " sha256 " + sha256(r.out) + " differs from its pin " + want->second);
        return r.out;
    }
    std::string text(const std::string& rel) {
        const auto data = bytes(rel);
        if (!data) throw EvidenceError(kExitIo, "sources.io.read", "cannot read " + rel);
        read[rel] = sha256(*data);
        std::string_view t(*data);
        if (startsWith(t, "\xEF\xBB\xBF")) t.remove_prefix(3);
        if (!validUtf8(t)) throw EvidenceError(kExitParse, "sources.parse.utf8", rel + " is not UTF-8");
        return std::string(t);
    }
    Json json(const std::string& rel) {
        std::string err;
        const auto v = parseJson(text(rel), &err);
        if (!v) throw EvidenceError(kExitParse, "sources.parse.json", "malformed JSON in " + rel + ": " + err);
        return *v;
    }
};

std::vector<std::string> claimIds() {
    std::vector<std::string> ids;
    for (int i = 1; i <= 20; ++i) ids.push_back(std::string("C") + (i < 10 ? "0" : "") + std::to_string(i));
    return ids;
}

// A reason or review key as Python compares it (None, a string or another value).
std::string valueKey(const Json& v) {
    if (v.isNull()) return "n";
    if (v.isString()) return "s:" + v.asString();
    return "j:" + dumps(v, Form::Compact);
}

// json.dumps turns a None dict key into "null" and numbers into their str().
std::string jsonKey(const Json& v) { return v.isNull() ? "null" : v.isBool() ? (v.asBool() ? "true" : "false") : pystr(v); }

Json countsObject(const std::map<std::string, std::int64_t>& m) {
    Json o = Json::object();
    for (const auto& [k, n] : m) o[k] = Json(n);
    return o;
}

// ---------------------------------------------------------------------------------------------------------- recount
struct ReviewKey {
    std::string reason;  // valueKey
    std::string work;
    bool operator<(const ReviewKey& o) const { return std::tie(reason, work) < std::tie(o.reason, o.work); }
};

struct Review {
    Json reason;
    Json link;
};

std::map<ReviewKey, Review> loadReviews(Inputs& inp, const Rule& rule) {
    std::vector<std::string> files;
    for (const std::string& name : inp.list("evidence/literature"))
        if (startsWith(name, "review-") && name.size() > 12 && name.substr(name.size() - 5) == ".json")
            files.push_back("evidence/literature/" + name);
    std::stable_sort(files.begin(), files.end(),
                     [](const std::string& a, const std::string& b) { return Rule::reviewOrder(a) < Rule::reviewOrder(b); });
    std::map<ReviewKey, Review> rev;
    for (const auto& rel : files) {
        const Json d = inp.json(rel);
        const Json& links = get(d, "links");
        if (!links.isArray()) continue;
        for (const Json& link : links.asArray()) {
            if (!link.isObject()) continue;
            rev[ReviewKey{valueKey(link["reason"]), rule.normKey(link["work_key"])}] = Review{link["reason"], link};
        }
    }
    return rev;
}

std::string useVerdict(const Rule& rule, const Json* review, bool counted) {
    const std::string verdict = review ? lower(textOr((*review)["verdict"])) : std::string();
    if (counted) return "counted";
    if (!review || !truthy(*review)) return "unreviewed";
    const auto it = rule.verdictMap.find(verdict);
    if (it != rule.verdictMap.end()) return it->second;
    return verdict.empty() ? "unreviewed" : verdict;
}

bool provenanceOk(const Rule& rule, const Json& link) {
    const Json& rv = link["revision"];
    const double revision = truthy(rv) && rv.isNumber() ? rv.asDouble() : 0.0;
    const bool src = truthy(link["source_url"]) || truthy(link["cache_source_url"]);
    return revision < static_cast<double>(rule.revisionGate) || (src && truthy(link["cache_sha256"]));
}

Json recount(Inputs& inp, const Rule& rule, const Json& sources) {
    const auto rev = loadReviews(inp, rule);
    std::map<std::string, std::int64_t> verdicts, perReasonCount;
    std::map<std::string, Json> perReasonKey;
    std::set<ReviewKey> linked;
    std::int64_t links = 0, contrary = 0, gated = 0;
    for (const auto& cid : claimIds()) {
        const std::string rel = "evidence/literature/" + cid + ".json";
        if (!inp.exists(rel)) continue;
        const Json d = inp.json(rel);
        const Json& reasons = get(d, "reasons");
        if (!reasons.isArray()) continue;
        for (const Json& r : reasons.asArray()) {
            const Json& rid = get(r, "id");
            const std::string ridKey = valueKey(rid);
            std::set<std::string> seen, seenGated;
            perReasonCount.try_emplace(jsonKey(rid), 0);
            const Json& ls = get(r, "links");
            if (ls.isArray()) {
                for (const Json& link : ls.asArray()) {
                    const std::string k = rule.normKey(get(link, "work_key"));
                    linked.insert(ReviewKey{ridKey, k});
                    const auto it = rev.find(ReviewKey{ridKey, k});
                    const Json* review = it == rev.end() ? nullptr : &it->second.link;
                    const bool countable = rule.countable(review) && get(link, "access").isString() &&
                                           get(link, "access").asString() == rule.linkAccess;
                    const bool ok = countable && !seen.count(k);
                    if (ok) {
                        seen.insert(k);
                        ++perReasonCount[jsonKey(rid)];
                    }
                    if (countable && !seenGated.count(k) && provenanceOk(rule, link)) {
                        seenGated.insert(k);
                        ++gated;
                    }
                    ++links;
                    ++verdicts[useVerdict(rule, review, ok)];
                }
            }
            const Json& cs = get(r, "contrary");
            if (cs.isArray()) {
                for (const Json& c : cs.asArray()) {
                    const std::string k = c.isObject() ? rule.normKey(c["work_key"]) : std::string();
                    if (!k.empty()) {
                        ++contrary;
                        ++verdicts["contrary"];
                    }
                }
            }
        }
    }
    Json recomputed = Json::object();
    recomputed["links_total"] = Json(links);
    recomputed["contrary_entries"] = Json(contrary);
    recomputed["counted_links"] = Json(verdicts.count("counted") ? verdicts["counted"] : std::int64_t{0});
    recomputed["verdicts"] = countsObject(verdicts);

    const Json& summ = get(sources, "summary");
    Json recorded = Json::object();
    for (const char* f : {"links_total", "contrary_entries", "counted_links"}) recorded[f] = get(summ, f);
    recorded["verdicts"] = get(summ, "verdicts").isObject() ? get(summ, "verdicts") : Json::object();

    Json diffs = Json::array();
    auto diff = [&](const std::string& field, const Json& a, const Json& b) {
        Json x = Json::object();
        x["field"] = Json(field);
        x["recorded"] = a;
        x["recomputed"] = b;
        diffs.push(std::move(x));
    };
    for (const char* f : {"links_total", "contrary_entries", "counted_links"})
        if (!pyEq(recorded[f], recomputed[f])) diff(f, recorded[f], recomputed[f]);
    std::set<std::string> names;
    for (const auto& [k, v] : recorded["verdicts"].asObject()) names.insert(k);
    for (const auto& [k, v] : verdicts) names.insert(k);
    for (const auto& v : names) {
        const Json a = recorded["verdicts"].contains(v) ? recorded["verdicts"][v] : Json(0);
        const Json b(verdicts.count(v) ? verdicts[v] : std::int64_t{0});
        if (!pyEq(a, b)) diff("verdicts." + v, a, b);
    }
    Json mdCounted;  // null when SOURCES.md has no `counted links: N`
    {
        static const std::regex re(R"(counted links:\s*(\d+))");
        const std::string md = inp.text("SOURCES.md");
        std::smatch m;
        if (std::regex_search(md, m, re)) mdCounted = Json(static_cast<std::int64_t>(std::stoll(m[1].str())));
    }
    if (!pyEq(mdCounted, recomputed["counted_links"])) diff("sources_md.counted_links", mdCounted, recomputed["counted_links"]);

    Json ev;
    if (inp.exists("evidence-register.json")) ev = get(inp.json("evidence-register.json"), "verifiedLinks");
    Json pg = Json::object();
    pg["counted"] = Json(gated);
    pg["evidence_register_verified_links"] = ev;
    pg["match"] = Json(pyEq(ev, Json(gated)));

    std::vector<std::pair<std::string, const Review*>> orphans;
    for (const auto& [key, r] : rev)
        if (!linked.count(key)) orphans.emplace_back(pystr(r.reason) + std::string(1, '\0') + key.work, &r);
    std::sort(orphans.begin(), orphans.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    Json orphanList = Json::array();
    for (const auto& [sortKey, r] : orphans) {
        Json o = Json::object();
        o["reason"] = r->reason;
        o["work_key"] = Json(sortKey.substr(sortKey.find('\0') + 1));
        orphanList.push(std::move(o));
    }

    Json out = Json::object();
    out["status"] = Json(diffs.asArray().empty() ? "pass" : "fail");
    out["recomputed"] = recomputed;
    out["recorded"] = recorded;
    out["sources_md_counted"] = mdCounted;
    out["differences"] = diffs;
    out["per_reason"] = countsObject(perReasonCount);
    out["provenance_gated"] = pg;
    out["orphan_reviews"] = orphanList;
    return out;
}

// ------------------------------------------------------------------------------------------------------------ cache
// base/rel when rel is a relative path that stays inside base (citations.py inside()).
std::optional<fs::path> inside(const fs::path& base, std::string rel) {
    if (rel.empty() || rel[0] == '/' || rel[0] == '\\') return std::nullopt;
    if (rel.size() >= 2 && std::isalpha(static_cast<unsigned char>(rel[0])) && rel[1] == ':') return std::nullopt;
    std::replace(rel.begin(), rel.end(), '\\', '/');
    const fs::path b = base.lexically_normal();
    const fs::path p = (b / pathFromUtf8(rel)).lexically_normal();
    const fs::path r = p.lexically_relative(b);
    if (r.empty() || r == "." || startsWith(pathToUtf8(r), "..")) return std::nullopt;
    return p;
}

Json cacheCheck(const Json& sources, const std::optional<fs::path>& cacheDir) {
    std::vector<const Json*> works;
    if (get(sources, "works").isArray())
        for (const Json& w : get(sources, "works").asArray()) works.push_back(&w);
    std::stable_sort(works.begin(), works.end(),
                     [](const Json* a, const Json* b) { return pystr(get(*a, "work_key")) < pystr(get(*b, "work_key")); });
    std::map<std::string, std::int64_t> counts;
    Json records = Json::array();
    for (const Json* wp : works) {
        const Json& w = *wp;
        const std::string cf = textOr(get(w, "cache_file"));
        if (cf.empty()) {
            ++counts["not-cached"];
            continue;
        }
        Json hashes = Json::array();
        std::set<std::string> hashSet;
        if (get(w, "cache_sha256_all").isArray())
            for (const Json& h : get(w, "cache_sha256_all").asArray())
                if (truthy(h)) {
                    hashes.push(h);
                    hashSet.insert(pystr(h));
                }
        if (hashes.asArray().empty() && get(w, "cache_status").isString() &&
            get(w, "cache_status").asString() == "hash-verified" && truthy(get(w, "cache_sha256"))) {
            hashes.push(get(w, "cache_sha256"));
            hashSet.insert(pystr(get(w, "cache_sha256")));
        }
        Json rec = Json::object();
        rec["work_key"] = get(w, "work_key");
        rec["cache_file"] = Json(cf);
        rec["recorded"] = hashes;
        std::string status;
        const auto p = cacheDir ? inside(*cacheDir, cf) : std::nullopt;
        std::error_code ec;
        if (!cacheDir) {
            status = "unchecked";
        } else if (hashes.asArray().empty()) {
            status = "name-only";
        } else if (!p || !fs::is_regular_file(*p, ec)) {
            status = "file absent";
        } else {
            const auto got = fileSha256(*p);
            if (!got) throw EvidenceError(kExitIo, "sources.io.cache", "cannot read cached copy " + cf);
            status = hashSet.count(*got) ? "hash-verified" : "hash-mismatch";
            rec["recomputed"] = Json(*got);
        }
        ++counts[status];
        if (status == "name-only" || status == "file absent" || status == "hash-mismatch") {
            rec["status"] = Json(status);
            records.push(std::move(rec));
        }
    }
    Json out = Json::object();
    out["status"] = Json(!cacheDir ? "absent" : counts["hash-mismatch"] ? "fail" : "pass");
    std::erase_if(counts, [](const auto& kv) { return kv.second == 0; });
    out["counts"] = countsObject(counts);
    out["records"] = records;
    return out;
}

// ------------------------------------------------------------------------------------------------------------- keys
using Id = std::pair<std::string, std::string>;  // (kind, id), kind doi | arxiv | key

std::string normDoi(const std::string& d) {
    static const std::regex prefix(R"(^https?://(dx\.)?doi\.org/)");
    std::string s = std::regex_replace(lower(strip(d)), prefix, "", std::regex_constants::format_first_only);
    if (startsWith(s, "doi:")) s = s.substr(4);
    return strip(rstripChars(s, ".,;:)]>*`'\""));
}

std::string normArxiv(const std::string& a) {
    static const std::regex version(R"(v\d+$)");
    return std::regex_replace(rstripChars(lower(strip(a)), "."), version, "");
}

struct BibEntry {
    std::string key;
    std::map<std::string, std::string> fields;
};

bool isWord(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }

// citations.py parse_bib: @type{key, ... \n} entries (ending at the first "\n}"), one `name = {value}` field per line.
std::vector<BibEntry> parseBib(const std::string& t) {
    static const std::regex field(R"((\w+)\s*=\s*\{(.*?)\}\s*,?\s*$)");
    std::vector<BibEntry> out;
    std::size_t i = 0;
    while (i < t.size()) {
        if (t[i] != '@') {
            ++i;
            continue;
        }
        std::size_t j = i + 1;
        while (j < t.size() && isWord(t[j])) ++j;
        if (j == i + 1 || j >= t.size() || t[j] != '{') {
            ++i;
            continue;
        }
        std::size_t k = j + 1;
        while (k < t.size() && t[k] != ',' && !isSpace(t[k])) ++k;
        if (k == j + 1 || k >= t.size() || t[k] != ',') {
            ++i;
            continue;
        }
        const std::size_t end = t.find("\n}", k + 1);
        if (end == std::string::npos) {
            ++i;
            continue;
        }
        BibEntry e;
        e.key = strip(t.substr(j + 1, k - j - 1));
        const std::string body = t.substr(k + 1, end - k - 1);
        std::size_t ls = 0;
        while (ls <= body.size()) {
            std::size_t le = body.find('\n', ls);
            if (le == std::string::npos) le = body.size();
            const std::string line = body.substr(ls, le - ls);
            std::smatch m;
            if (std::regex_search(line, m, field)) e.fields[lower(m[1].str())] = m[2].str();
            ls = le + 1;
        }
        out.push_back(std::move(e));
        i = end + 2;
    }
    return out;
}

void withArxivDois(std::set<Id>& ids) {
    const std::set<Id> first = ids;
    for (const auto& [kind, i] : first)
        if (kind == "doi" && startsWith(i, kArxivDoi)) ids.insert({"arxiv", normArxiv(i.substr(std::string(kArxivDoi).size()))});
    const std::set<Id> second = ids;
    for (const auto& [kind, i] : second)
        if (kind == "arxiv") ids.insert({"doi", kArxivDoi + i});
}

Json keysCheck(Inputs& inp, const Json& sources) {
    const auto bib = parseBib(inp.text("bibliography.bib"));
    std::set<std::string> bibKeys;
    std::set<Id> bibIds;
    for (const auto& b : bib) {
        bibKeys.insert(b.key);
        if (auto it = b.fields.find("doi"); it != b.fields.end() && !it->second.empty()) bibIds.insert({"doi", normDoi(it->second)});
        if (auto it = b.fields.find("eprint"); it != b.fields.end() && !it->second.empty())
            bibIds.insert({"arxiv", normArxiv(it->second)});
    }
    withArxivDois(bibIds);

    std::map<Id, std::vector<const Json*>> reg;
    if (get(sources, "works").isArray()) {
        for (const Json& w : get(sources, "works").asArray()) {
            const std::string wk = lower(strip(textOr(get(w, "work_key"))));
            std::set<Id> ids;
            if (truthy(get(w, "doi"))) ids.insert({"doi", normDoi(pystr(get(w, "doi")))});
            if (truthy(get(w, "arxiv"))) ids.insert({"arxiv", normArxiv(pystr(get(w, "arxiv")))});
            if (startsWith(wk, "doi:")) ids.insert({"doi", normDoi(wk.substr(4))});
            if (startsWith(wk, "arxiv:")) ids.insert({"arxiv", normArxiv(wk.substr(6))});
            const std::set<Id> snapshot = ids;  // one pass: an arXiv id derived from a DOI adds no further DOI
            for (const auto& [kind, i] : snapshot) {
                if (kind == "doi" && startsWith(i, kArxivDoi)) ids.insert({"arxiv", normArxiv(i.substr(std::string(kArxivDoi).size()))});
                if (kind == "arxiv") ids.insert({"doi", kArxivDoi + i});
            }
            for (const auto& x : ids) reg[x].push_back(&w);
        }
    }

    static const std::regex doiRe(R"((?:\bdoi:\s*|https?://(?:dx\.)?doi\.org/)(10\.\d{4,9}/[^\s<>"'\]\[`,;|]+))",
                                  std::regex::ECMAScript | std::regex::icase);
    static const std::regex arxivRe(
        R"((?:\barXiv:\s*|arxiv\.org/(?:abs|pdf)/)((?:\d{4}\.\d{4,5})|(?:[a-z\-]+(?:\.[A-Z]{2})?/\d{7}))(?:v\d+)?)",
        std::regex::ECMAScript | std::regex::icase);
    static const std::regex groupRe(R"(\[([^\[\]]*@[^\[\]]*)\])");
    static const std::regex keyRe(R"((?:^|[\s;,])@([A-Za-z][A-Za-z0-9_:\-]*))");
    static const std::regex citeRe(R"(\\cite[tp]?\{([^}]*)\})");
    // MG-1933: the same patterns over the manuscript and, when the paper folder has one, the technical report.
    auto scan = [&](const std::string& text, std::map<Id, std::set<std::int64_t>>& found) {
    const auto lines = splitLines(text);
    for (std::size_t n = 0; n < lines.size(); ++n) {
        const std::string& line = lines[n];
        const auto lineNo = static_cast<std::int64_t>(n + 1);
        for (std::sregex_iterator it(line.begin(), line.end(), doiRe), e; it != e; ++it) {
            const std::string d = normDoi((*it)[1].str());
            if (!d.empty()) found[{"doi", d}].insert(lineNo);
        }
        for (std::sregex_iterator it(line.begin(), line.end(), arxivRe), e; it != e; ++it)
            found[{"arxiv", normArxiv((*it)[1].str())}].insert(lineNo);
        for (std::sregex_iterator it(line.begin(), line.end(), groupRe), e; it != e; ++it) {
            const std::string g = (*it)[1].str();
            for (std::sregex_iterator k(g.begin(), g.end(), keyRe), ke; k != ke; ++k) found[{"key", (*k)[1].str()}].insert(lineNo);
        }
        for (std::sregex_iterator it(line.begin(), line.end(), citeRe), e; it != e; ++it) {
            const std::string g = (*it)[1].str();
            std::size_t s = 0;
            while (s <= g.size()) {
                std::size_t c = g.find(',', s);
                if (c == std::string::npos) c = g.size();
                const std::string k = strip(g.substr(s, c - s));
                if (!k.empty()) found[{"key", k}].insert(lineNo);
                s = c + 1;
            }
        }
    }
    };
    std::map<Id, std::set<std::int64_t>> found, foundReport;
    scan(inp.text("manuscript.md"), found);
    {
        std::error_code ec;  // present but not a readable file (a folder, say): an input error from text()
        if (inp.pin ? inp.exists("technical-report.md") : fs::exists(inp.path("technical-report.md"), ec)) scan(inp.text("technical-report.md"), foundReport);
    }
    for (const auto& [id, lineSet] : foundReport) found[id];  // report-only ids get a row with no manuscript lines

    std::map<std::string, std::int64_t> counts;
    bool fail = false;
    Json ids = Json::array();
    for (const auto& [id, lineSet] : found) {
        const auto& [kind, i] = id;
        Json item = Json::object();
        item["kind"] = Json(kind);
        item["id"] = Json(i);
        Json ls = Json::array();
        for (auto l : lineSet) ls.push(Json(l));
        item["lines"] = ls;
        if (auto rit = foundReport.find(id); rit != foundReport.end()) {
            Json rl = Json::array();
            for (auto l : rit->second) rl.push(Json(l));
            item["report_lines"] = rl;
        }
        std::string status;
        const auto wit = kind != "key" ? reg.find(id) : reg.end();
        const bool hasWorks = wit != reg.end() && !wit->second.empty();
        if (kind == "key") {
            status = bibKeys.count(i) ? "ok" : "missing";
        } else if (bibIds.count(id)) {
            status = hasWorks ? "ok" : "register-gap";
        } else if (hasWorks) {
            std::set<std::string> compared, other;
            for (const Json* w : wit->second) {
                if (truthy(get(*w, "compared_system"))) compared.insert(pystr(get(*w, "compared_system")));
                if (get(*w, "used_in").isArray())
                    for (const Json& u : get(*w, "used_in").asArray()) {
                        const Json& v = get(u, "verdict");
                        if (v.isString() && (v.asString() == "contrary" || v.asString() == "partial")) other.insert(v.asString());
                    }
            }
            auto join = [](const std::set<std::string>& s, const char* sep) {
                std::string r;
                for (const auto& x : s) r += (r.empty() ? "" : sep) + x;
                return r;
            };
            if (!compared.empty()) {
                status = "exempt";
                item["reason"] = Json("compared system " + join(compared, ", "));
            } else if (!other.empty()) {
                status = "exempt";
                item["reason"] = Json(join(other, " and ") + " use in the register");
            } else {
                status = "bib-gap";
            }
        } else {
            status = "missing";
        }
        item["status"] = Json(status);
        ++counts[status];
        fail = fail || status == "bib-gap" || status == "register-gap" || status == "missing";
        ids.push(std::move(item));
    }
    Json out = Json::object();
    out["status"] = Json(fail ? "fail" : "pass");
    out["counts"] = countsObject(counts);
    out["identifiers"] = ids;
    return out;
}

// ----------------------------------------------------------------------------------------------------------- claims
struct ClaimsResult {
    Json rows = Json::array();
    Json limitations = Json::array();
    bool missingSource = false;
};

ClaimsResult claimsMap(Inputs& inp, const Rule& rule, const Json& sources) {
    std::set<std::string> registered;
    if (get(sources, "works").isArray())
        for (const Json& w : get(sources, "works").asArray()) registered.insert(rule.normKey(get(w, "work_key")));
    ClaimsResult out;
    std::set<std::tuple<std::string, std::string, std::string, std::string>> rows;
    std::map<std::tuple<std::string, std::string, std::string, std::string>, Json> reasonValues;
    for (const auto& cid : claimIds()) {
        const std::string rel = "evidence/literature/" + cid + ".json";
        if (!inp.exists(rel)) continue;
        const Json d = inp.json(rel);
        Json lim = Json::object();
        lim["claim"] = Json(cid);
        const Json& text = get(d, "limitation");
        if (text.isString() && !strip(text.asString()).empty()) {
            lim["status"] = Json("stated");
            lim["text"] = text;
        } else {
            lim["status"] = Json("no-limitation-stated");
        }
        out.limitations.push(std::move(lim));
        const Json& reasons = get(d, "reasons");
        if (!reasons.isArray()) continue;
        for (const Json& r : reasons.asArray()) {
            const Json& ls = get(r, "links");
            if (!ls.isArray()) continue;
            for (const Json& link : ls.asArray()) {
                const std::string k = rule.normKey(get(link, "work_key"));
                const std::string status =
                    !registered.count(k) ? "missing-source" : !provenanceOk(rule, link) ? "provenance-ungated" : "ok";
                out.missingSource = out.missingSource || status == "missing-source";
                const auto key = std::make_tuple(cid, jsonKey(get(r, "id")), k, status);
                rows.insert(key);
                reasonValues[key] = get(r, "id");
            }
        }
    }
    for (const auto& key : rows) {
        Json row = Json::object();
        row["claim"] = Json(std::get<0>(key));
        row["reason"] = reasonValues[key];
        row["work_key"] = Json(std::get<2>(key));
        row["status"] = Json(std::get<3>(key));
        out.rows.push(std::move(row));
    }
    return out;
}

// ---------------------------------------------------------------------------------------------------------- privacy
// --public: absolute paths, MidiGenesis-out locators, sk- keys, api_key=/token=/secret= values and runs of 40 or more
// hex or base64 characters become [redacted]; a sha256 field holding exactly 64 lowercase hex characters is kept.
struct Redactor {
    std::int64_t count = 0;

    std::string text(std::string s) {
        static const std::regex patterns[] = {
            std::regex(R"([^\s"'`<>|]*MidiGenesis-out[^\s"'`<>|]*)"),
            std::regex(R"([A-Za-z]:[\\/][^\s"'`<>|]*)"),
            std::regex(R"(/(?:home|Users|root)/[^\s"'`<>|]*)"),
            std::regex(R"(sk-[A-Za-z0-9_\-]{20,})"),
            std::regex(R"((?:api_key|token|secret)=[^\s&"'`]+)"),
            std::regex(R"([A-Za-z0-9+/=]{40,})"),
        };
        for (const auto& re : patterns) {
            std::string out;
            std::size_t last = 0;
            for (std::sregex_iterator it(s.begin(), s.end(), re), e; it != e; ++it) {
                out += s.substr(last, static_cast<std::size_t>(it->position()) - last) + "[redacted]";
                last = static_cast<std::size_t>(it->position() + it->length());
                ++count;
            }
            s = out + s.substr(last);
        }
        return s;
    }

    static bool isSha256(const std::string& field, const Json& v) {
        if (field.find("sha256") == std::string::npos || !v.isString() || v.asString().size() != 64) return false;
        const std::string& h = v.asString();
        return std::all_of(h.begin(), h.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
    }

    Json value(const Json& v, const std::string& field) {
        if (v.isString()) return isSha256(field, v) ? v : Json(text(v.asString()));
        if (v.isArray()) {
            Json a = Json::array();
            for (const Json& x : v.asArray()) a.push(value(x, field));
            return a;
        }
        if (v.isObject()) {
            Json o = Json::object();
            for (const auto& [k, x] : v.asObject()) o[text(k)] = value(x, k);
            return o;
        }
        return v;
    }
};

// -------------------------------------------------------------------------------------------------------------- md
std::string countsLine(const Json& counts) {
    std::string s;
    for (const auto& [k, v] : counts.asObject()) s += (s.empty() ? "" : ", ") + k + " " + pystr(v);
    return s.empty() ? "none" : s;
}

std::string markdown(const Json& r) {
    const Json &keys = r["keys"], &rc = r["recount"], &cache = r["cache"];
    std::string md = "# Sources check (mg_evidence sources check, MG-1017)\n\n";
    md += "Offline and read-only; counting rule version " + pystr(r["rule"]["version"]) + " (" + r["rule"]["source"].asString() +
          "). Findings are for the research lead; the check edits nothing.\n\n";
    md += "- Outcome: **" + r["outcome"].asString() + "** (keys " + keys["status"].asString() + ", recount " +
          rc["status"].asString() + ", cache " + cache["status"].asString() + ")\n\n## Recount\n\n";
    md += "- Counted links recomputed " + pystr(rc["recomputed"]["counted_links"]) + ", recorded " +
          pystr(rc["recorded"]["counted_links"]) + ", SOURCES.md " + pystr(rc["sources_md_counted"]) + "; links " +
          pystr(rc["recomputed"]["links_total"]) + ", contrary entries " + pystr(rc["recomputed"]["contrary_entries"]) + "\n";
    md += "- Provenance-gated count " + pystr(rc["provenance_gated"]["counted"]) + "; evidence-register verifiedLinks " +
          pystr(rc["provenance_gated"]["evidence_register_verified_links"]) + "\n";
    for (const Json& d : rc["differences"].asArray())
        md += "- Difference " + d["field"].asString() + ": recorded " + pystr(d["recorded"]) + ", recomputed " +
              pystr(d["recomputed"]) + "\n";
    md += "\n## Cache\n\n";
    if (cache["status"].asString() == "absent") md += "cache absent: no cache folder found (not a failure).\n";
    else md += "- Counts: " + countsLine(cache["counts"]) + "\n";
    for (const Json& x : cache["records"].asArray())
        md += "- " + x["status"].asString() + ": " + pystr(x["work_key"]) + " `" + x["cache_file"].asString() + "`\n";
    md += "\n## Manuscript identifiers\n\n- Counts: " + countsLine(keys["counts"]) + "\n";
    for (const Json& i : keys["identifiers"].asArray())
        if (i["status"].asString() != "ok")
            md += "- " + i["status"].asString() + " " + i["kind"].asString() + " " + i["id"].asString() +
                  (i.contains("reason") ? " (" + i["reason"].asString() + ")" : "") + "\n";
    md += "\n## Claims\n\n";
    for (const Json& c : r["claims"].asArray())
        if (c["status"].asString() != "ok")
            md += "- " + c["status"].asString() + ": " + c["claim"].asString() + " " + pystr(c["reason"]) + " " +
                  c["work_key"].asString() + "\n";
    for (const Json& l : r["limitations"].asArray())
        md += "- " + l["claim"].asString() + " limitation: " +
              (l.contains("text") ? l["text"].asString() : std::string("no-limitation-stated")) + "\n";
    return md;
}

// ---------------------------------------------------------------------------------------------------------- command
fs::path absPath(const std::string& s) { return fs::absolute(pathFromUtf8(s)).lexically_normal(); }

bool within(const fs::path& p, const fs::path& base) {
    const fs::path r = p.lexically_relative(base);
    return !r.empty() && !startsWith(pathToUtf8(r), "..");
}

bool lowerHex(const std::string& s, std::size_t n) {
    return s.size() == n && std::all_of(s.begin(), s.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

// MG-1116: the pins file `{ schema mg.sources_paper_pins.v1, commit, path, files: [{ path, sha256 }] }` and the tree of
// <commit>:<path> under the repository root.
PaperPin loadPaperPin(const fs::path& file, const fs::path& root) {
    const auto b = readBytes(file);
    if (!b) throw EvidenceError(kExitIo, "sources.io.pins", "pins file not found: " + pathToUtf8(file.filename()));
    std::string err;
    const auto v = parseJson(crlfToLf(*b), &err);
    if (!v || !v->isObject() || get(*v, "schema").asString() != "mg.sources_paper_pins.v1" ||
        !lowerHex(get(*v, "commit").asString(), 40) || get(*v, "path").asString().empty() || !get(*v, "files").isArray())
        throw pinError(pathToUtf8(file.filename()) + " is not mg.sources_paper_pins.v1 (commit, path, files)");
    PaperPin p{root, get(*v, "commit").asString(), get(*v, "path").asString(), {}, {}};
    for (const Json& f : get(*v, "files").asArray()) {
        const std::string rel = get(f, "path").asString(), sha = get(f, "sha256").asString();
        if (rel.empty() || !lowerHex(sha, 64) || !p.sha.emplace(rel, sha).second)
            throw pinError(pathToUtf8(file.filename()) + ": a files row needs a unique path and a 64-hex sha256");
    }
    const ProcResult t = runGit(root, {"ls-tree", "-r", "--name-only", p.commit, "--", p.path + "/"});
    if (t.rc != 0)
        throw pinError("commit " + p.commit + " is not in the repository at " + pathToUtf8(root));
    std::size_t at = 0;
    while (at < t.out.size()) {
        std::size_t end = t.out.find('\n', at);
        if (end == std::string::npos) end = t.out.size();
        const std::string line = t.out.substr(at, end - at);
        if (startsWith(line, p.path + "/")) p.tree.insert(line.substr(p.path.size() + 1));
        at = end + 1;
    }
    if (p.tree.empty()) throw pinError(p.commit + ":" + p.path + " holds no files");
    return p;
}

Outcome runCheck(const Args& a) {
    const auto paperArg = a.value("paper-dir");
    const auto pinsArg = a.value("paper-pins");
    if (!paperArg && !pinsArg)
        throw EvidenceError(kExitUsage, "sources.usage.paper_dir", "sources check needs --paper-dir DIR or --paper-pins FILE");
    if (paperArg && pinsArg)
        throw EvidenceError(kExitUsage, "sources.usage.paper_dir", "give --paper-dir DIR or --paper-pins FILE, not both");
    std::optional<PaperPin> pin;
    if (pinsArg) pin = loadPaperPin(absPath(*pinsArg), absPath(a.value("root").value_or(".")));
    const fs::path paper = pin ? pin->root / pathFromUtf8(pin->path) : absPath(*paperArg);
    std::optional<fs::path> out;
    if (a.value("out-dir")) {
        out = absPath(*a.value("out-dir"));
        if (within(*out, paper))
            throw EvidenceError(kExitUsage, "sources.usage.out_dir_inside",
                                "--out-dir must not be inside the paper folder (it is read-only)");
    }
    std::error_code ec;
    if (!pin && !fs::is_directory(paper, ec)) throw EvidenceError(kExitIo, "sources.io.paper_dir", "paper folder not found");

    Rule rule;
    if (const auto rf = a.value("rule")) {
        const auto bytes = readBytes(absPath(*rf));
        if (!bytes) throw EvidenceError(kExitIo, "sources.io.rule", "rule file not found: " + pathToUtf8(pathFromUtf8(*rf).filename()));
        rule = parseRule(crlfToLf(*bytes), "file", pathToUtf8(pathFromUtf8(*rf).filename()));
    } else {
        rule = parseRule(sources::kEmbeddedRuleV1, "embedded", "rule-v1.json");
    }

    Inputs inp{paper, {}, pin};
    for (const char* rel : kRequired)
        if (!inp.exists(rel)) throw EvidenceError(kExitIo, "sources.io.missing_input", std::string("missing input ") + rel);
    const Json sources = inp.json("sources.json");
    if (!sources.isObject()) throw EvidenceError(kExitParse, "sources.parse.sources", "sources.json is not a JSON object");

    std::optional<fs::path> cacheDir;
    if (const auto it = a.lists.find("pdf-dir"); it != a.lists.end())
        for (const auto& d : it->second)
            if (fs::is_directory(absPath(d), ec)) {
                cacheDir = absPath(d);
                break;
            }

    Json r = Json::object();
    r["schema"] = Json(kSchema);
    Json ruleInfo = Json::object();
    ruleInfo["version"] = Json(rule.version);
    ruleInfo["source"] = Json(rule.source);
    ruleInfo["rule_sha256"] = Json(rule.sha256);
    r["rule"] = ruleInfo;
    r["recount"] = recount(inp, rule, sources);
    r["cache"] = cacheCheck(sources, cacheDir);
    r["keys"] = keysCheck(inp, sources);
    ClaimsResult cm = claimsMap(inp, rule, sources);
    r["claims"] = cm.rows;
    r["limitations"] = cm.limitations;
    const bool fail = r["keys"]["status"].asString() == "fail" || r["recount"]["status"].asString() == "fail" ||
                      r["cache"]["status"].asString() == "fail" || cm.missingSource;
    r["outcome"] = Json(fail ? "fail" : "pass");
    Json inputs = Json::array();
    for (const auto& [path, sha] : inp.read) {
        Json x = Json::object();
        x["path"] = Json(path);
        x["sha256"] = Json(sha);
        inputs.push(std::move(x));
    }
    r["inputs"] = inputs;

    const bool pub = a.flag("public");
    std::string md = markdown(r);
    Json privacy = Json::object();
    privacy["public"] = Json(pub);
    if (pub) {
        Redactor red;  // counts the redactions of the result; the md view (same strings) is redacted separately
        r = red.value(r, "");
        md = Redactor{}.text(md);
        privacy["redactions"] = Json(red.count);
    } else {
        privacy["redactions"] = Json(0);
    }
    r["privacy"] = privacy;

    if (out) {
        fs::create_directories(*out, ec);
        if (!atomicWrite(*out / "sources-check.json", dumps(r, Form::Pretty)) || !atomicWrite(*out / "sources-check.md", md))
            throw EvidenceError(kExitIo, "sources.io.write", "cannot write the report to --out-dir");
    }
    Outcome o = Outcome::ok(r);
    o.text = "sources-check: " + r["outcome"].asString() + " keys " + r["keys"]["status"].asString() + " recount " +
             r["recount"]["status"].asString() + " cache " + r["cache"]["status"].asString() + " claims " +
             (cm.missingSource ? "fail" : "pass") + "\n";
    return o;
}

}  // namespace

std::vector<Command> sourcesCommands() {
    Command c;
    c.name = "sources check";
    c.summary = "offline citation and source checks of a paper folder: keys, recount, cache, claims (MG-1017)";
    c.schema = kSchema;
    c.usage = "--paper-dir DIR | --paper-pins FILE [--root DIR] [--pdf-dir DIR]... [--rule FILE] [--out-dir DIR] [--public]";
    c.valueOptions = {"paper-dir", "paper-pins", "root", "rule", "out-dir"};
    c.listOptions = {"pdf-dir"};
    c.flagOptions = {"public"};
    c.run = runCheck;
    return {c};
}

}  // namespace mgevidence
