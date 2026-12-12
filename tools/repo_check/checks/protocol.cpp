// protocol (CTest governance.protocol, governance.protocol_negative; MG-145; batch R6-278, MG-854): the experimental
// protocol checker, ported from scripts/protocol_check.py with the same rules, PROTOCOL/MANIFEST/REFUSED lines, summary
// and exit codes; its negative suite (tests/scripts/test_protocol_check.py) is the self-test.
//   mg_repo_check protocol check [--root DIR]
//   mg_repo_check protocol freeze VERSION [--by NAME] [--root DIR]
//   mg_repo_check protocol manifest FILE [--root DIR]
//   mg_repo_check protocol --self-test | --plant DIR
// check    validates docs/lab/engineering/protocol: version index and frozen-version hashes, preregistration fields,
//          outcomes against docs/metrics/metric-registry.json, arms, analysis plan, the prompt sets (disjoint by id and
//          normalised text, sizes, holdout fraction), the holdout hash commitment, holdout leaks into the declared
//          tuning paths, the human-evidence record and, when present, the human-study status record.
// freeze   records a draft version's SHA-256 in the index; refuses an already-frozen version or a failing check.
// manifest validates a reproducibility manifest against the frozen protocol.
// Exit 0 clean, 1 problems, 2 IO/JSON error ('error: ...') or a usage error (stderr).
#include <algorithm>
#include <chrono>
#include <ctime>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <regex>
#include <set>

#include "midigenesis/core/project.h"  // MG-1026: product SHA-256 (was the oracle copy)
#include "checks/register_util.h"

namespace mg::repo_check {
namespace {

using py::Value;

const char* kProtoRel = "docs/lab/engineering/protocol";
const std::vector<std::string> kRequired = {"schema",     "version",  "predecessor", "rationale",      "hypotheses",
                                            "outcomes",   "human_scales", "arms",    "blinding",       "sample_size",
                                            "analysis",   "prompts",  "holdout_sha256", "tuning_paths"};
const std::vector<std::string> kAnalysis = {"test", "alpha", "correction", "effect_size", "bootstrap_resamples"};
const std::vector<std::string> kBlinding = {"anonymisation", "ordering", "renderer"};

struct ProtocolError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// ---- small Python equivalents

// Iteration over a JSON value as Python's `for x in v` does (lists, dict keys, string characters).
std::vector<Value> iter(const Value& v) {
    if (v.isArr()) return v.items();
    std::vector<Value> out;
    if (v.isObj()) {
        for (const auto& k : v.keys()) out.push_back(Value::string(k));
        return out;
    }
    if (v.isStr()) {
        for (char32_t c : py::codepoints(v.str())) {
            std::string s;
            py::appendUtf8(s, c);
            out.push_back(Value::string(s));
        }
        return out;
    }
    py::raise(py::ErrorKind::Type, "'" + v.typeName() + "' object is not iterable");
}

// d.get(key, default) where d must be a dict.
Value get(const Value& d, std::string_view key, Value def = Value()) { return d.get(key, std::move(def)); }

// (x or {}) for a dict-valued field.
Value orEmpty(const Value& v) { return v.truthy() ? v : Value::object(); }

bool contains(const std::vector<Value>& set, const Value& v) {
    return std::any_of(set.begin(), set.end(), [&](const Value& x) { return py::eq(x, v); });
}

bool isPyInt(const Value& v) { return v.isInt() || v.isBool(); }

std::string head12(const std::string& s) {
    std::string out;
    std::size_t n = 0;
    for (char32_t c : py::codepoints(s)) {
        if (n++ == 12) break;
        py::appendUtf8(out, c);
    }
    return out;
}

std::string normText(const std::string& s) {
    std::string out;
    for (const auto& w : py::split(py::lowerAscii(s))) out += (out.empty() ? "" : " ") + w;
    return out;
}

// str(value) for a JSON value (Python str()).
std::string pstr(const Value& v) { return py::str(v); }

// Path / value: a str joins (an empty one leaves the folder unchanged), anything else is a TypeError.
fs::path join(const fs::path& dir, const Value& rel) {
    if (!rel.isStr())
        py::raise(py::ErrorKind::Type, "unsupported operand type(s) for /: 'WindowsPath' and '" + rel.typeName() + "'");
    if (rel.str().empty()) return dir;
    return dir / pathFromUtf8(rel.str());
}

std::optional<std::string> readBytes(const fs::path& p) {
    std::error_code ec;
    if (!fs::is_regular_file(p, ec)) return std::nullopt;
    std::ifstream in(p, std::ios::binary);
    if (!in) return std::nullopt;
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

std::string osError(const fs::path& p) {
    std::error_code ec;
    if (fs::is_directory(p, ec)) return "[Errno 13] Permission denied: " + sreg::pathRepr(p);
    return "[Errno 2] No such file or directory: " + sreg::pathRepr(p);
}

std::string shaFile(const fs::path& p) {
    auto raw = readBytes(p);
    if (!raw) throw ProtocolError("cannot read " + sreg::nativeStr(p) + ": " + osError(p));
    return mg::sha256Hex(std::string(py::replaceAll(*raw, "\r\n", "\n")));
}

// json.loads(p.read_text(encoding="utf-8-sig")); ProtocolError("cannot read <p>: <e>") on failure.
Value load(const fs::path& p) {
    auto text = py::readText(p);
    if (!text) throw ProtocolError("cannot read " + sreg::nativeStr(p) + ": " + osError(p));
    std::string t = std::move(*text);
    if (t.rfind("\xEF\xBB\xBF", 0) == 0) t.erase(0, 3);
    std::string err;
    auto v = py::loads(t, &err);
    if (!v) throw ProtocolError("cannot read " + sreg::nativeStr(p) + ": " + err);
    return *v;
}

// Python `\b`: a boundary between a word and a non-word code point (text ends count as non-word).
char32_t cpBefore(const std::string& s, std::size_t i) {
    if (i == 0) return 0;
    std::size_t b = i - 1;
    while (b > 0 && (static_cast<unsigned char>(s[b]) & 0xC0) == 0x80 && i - b < 4) --b;
    const auto cps = py::codepoints(std::string_view(s).substr(b, i - b));
    return cps.empty() ? 0 : cps.back();
}
char32_t cpAt(const std::string& s, std::size_t i) {
    if (i >= s.size()) return 0;
    const auto cps = py::codepoints(std::string_view(s).substr(i, std::min<std::size_t>(4, s.size() - i)));
    return cps.empty() ? 0 : cps.front();
}
bool word(char32_t c) { return c != 0 && regutil::wordChar(c); }
bool boundary(const std::string& s, std::size_t i) { return word(cpBefore(s, i)) != word(cpAt(s, i)); }

// re.search(r"\b" + re.escape(needle) + r"\b", text)
bool searchWord(const std::string& text, const std::string& needle) {
    if (needle.empty()) {
        for (std::size_t i = 0; i <= text.size(); ++i)
            if (boundary(text, i)) return true;
        return false;
    }
    for (std::size_t pos = text.find(needle); pos != std::string::npos; pos = text.find(needle, pos + 1))
        if (boundary(text, pos) && boundary(text, pos + needle.size())) return true;
    return false;
}

// ---- the protocol tree

struct Version {
    long long n = 0;
    Value entry;
    Value pre;
};

struct Protocol {
    fs::path root, dir;
    Value index;
    std::vector<Version> versions;  // dict insertion order
    std::vector<Value> metrics;

    explicit Protocol(const fs::path& r) : root(r), dir(r / pathFromUtf8(kProtoRel)) {
        index = load(dir / "index.json");
        for (const auto& v : iter(get(index, "versions", Value::array()))) {
            const Value& num = v["version"];
            if (!isPyInt(num) && !num.isFloat())
                py::raise(py::ErrorKind::Type, "'<' not supported between instances of '" + num.typeName() + "' and 'int'");
            const long long n = num.integer();
            Value pre = load(join(dir, v["file"]));
            if (auto* cur = find(n)) {
                cur->entry = v;
                cur->pre = std::move(pre);
            } else {
                versions.push_back({n, v, std::move(pre)});
            }
        }
        const Value reg = load(r / "docs" / "metrics" / "metric-registry.json");
        for (const auto& m : iter(get(reg, "metrics", Value::array()))) metrics.push_back(m["id"]);
    }
    Version* find(long long n) {
        for (auto& v : versions)
            if (v.n == n) return &v;
        return nullptr;
    }
    const Version* findValue(const Value& key) const {
        for (const auto& v : versions)
            if (py::eq(Value::integer(v.n), key)) return &v;
        return nullptr;
    }
    std::vector<const Version*> sorted() const {
        std::vector<const Version*> out;
        for (const auto& v : versions) out.push_back(&v);
        std::sort(out.begin(), out.end(), [](const Version* a, const Version* b) { return a->n < b->n; });
        return out;
    }
    long long latestN() const {
        long long m = versions.front().n;
        for (const auto& v : versions) m = std::max(m, v.n);
        return m;
    }
    Value latest() const {
        if (versions.empty()) return Value::object();
        const long long m = latestN();
        for (const auto& v : versions)
            if (v.n == m) return v.pre;
        return Value::object();
    }
    std::pair<Value, Value> promptSets(const Value& pre) const {
        const Value p = get(pre, "prompts", Value::object());
        Value t = load(join(dir, get(p, "tuning", Value::string(""))));
        Value h = load(join(dir, get(p, "holdout", Value::string(""))));
        return {std::move(t), std::move(h)};
    }
};

using Problems = std::vector<std::string>;

void checkVersion(long long n, const Value& entry, const Value& pre, const Protocol& proto, Problems& problems) {
    const std::string tag = "PROTOCOL v" + std::to_string(n);
    for (const auto& f : kRequired)
        if (!pre.contains(f)) problems.push_back(tag + " missing field '" + f + "'");
    if (!py::eq(get(pre, "schema"), Value::string("midigenesis.preregistration")) ||
        !py::eq(get(pre, "version"), Value::integer(n)))
        problems.push_back(tag + " schema/version mismatch");
    if (n > 1) {
        if (!py::eq(get(pre, "predecessor"), Value::integer(n - 1)))
            problems.push_back(tag + " predecessor must be " + std::to_string(n - 1));
        const Value r = get(pre, "rationale");
        if (!r.truthy() || py::strip(pstr(r)).empty()) problems.push_back(tag + " rationale required for a new version");
    }
    const Value status = get(entry, "status");
    if (py::eq(status, Value::string("frozen"))) {
        const Value recorded = get(entry, "sha256");
        const std::string actual = shaFile(join(proto.dir, entry["file"]));
        if (!py::eq(recorded, Value::string(actual)))
            problems.push_back(tag + " frozen content changed (sha256 " + actual.substr(0, 12) + " != recorded " +
                               head12(pstr(recorded)) + "); create a new version instead");
    } else if (!py::eq(status, Value::string("draft"))) {
        problems.push_back(tag + " bad status '" + pstr(status) + "'");
    }
    const auto scalesList = iter(get(pre, "human_scales", Value::array()));
    std::vector<Value> scales;
    for (const auto& s : scalesList) scales.push_back(get(s, "id"));
    for (const auto& s : scalesList) {
        const Value levels = get(s, "levels");
        if (!get(s, "question").truthy() || !isPyInt(levels) || levels.integer() < 2)
            problems.push_back(tag + " human scale " + pstr(get(s, "id")) + " needs a question and >= 2 levels");
    }
    const auto outcomeList = iter(get(pre, "outcomes", Value::array()));
    std::vector<Value> outcomes;
    for (const auto& o : outcomeList) outcomes.push_back(get(o, "id"));
    bool primary = false;
    for (const auto& o : outcomeList) primary = primary || get(o, "primary").truthy();
    if (!primary) problems.push_back(tag + " needs at least one primary outcome");
    for (const auto& o : outcomeList) {
        const Value kind = get(o, "kind");
        if (py::eq(kind, Value::string("metric"))) {
            if (!contains(proto.metrics, get(o, "metric")))
                problems.push_back(tag + " outcome " + pstr(get(o, "id")) + " unknown metric " + pstr(get(o, "metric")));
        } else if (py::eq(kind, Value::string("human"))) {
            if (!contains(scales, get(o, "scale")))
                problems.push_back(tag + " outcome " + pstr(get(o, "id")) + " unknown human scale " + pstr(get(o, "scale")));
        } else {
            problems.push_back(tag + " outcome " + pstr(get(o, "id")) + " bad kind '" + pstr(kind) + "'");
        }
    }
    for (const auto& h : iter(get(pre, "hypotheses", Value::array()))) {
        if (!get(h, "statement").truthy() || !get(h, "outcomes").truthy())
            problems.push_back(tag + " hypothesis " + pstr(get(h, "id")) + " needs a statement and outcomes");
        for (const auto& oid : iter(get(h, "outcomes", Value::array())))
            if (!contains(outcomes, oid))
                problems.push_back(tag + " hypothesis " + pstr(get(h, "id")) + " cites unknown outcome " + pstr(oid));
    }
    // arms = {a.get("id"): a}: first-insertion order, the last arm with an id wins.
    std::vector<std::pair<Value, Value>> arms;
    for (const auto& a : iter(get(pre, "arms", Value::array()))) {
        const Value id = get(a, "id");
        auto it = std::find_if(arms.begin(), arms.end(), [&](const auto& x) { return py::eq(x.first, id); });
        if (it != arms.end()) it->second = a;
        else arms.push_back({id, a});
    }
    std::vector<Value> armIds;
    for (const auto& [id, a] : arms) armIds.push_back(id);
    bool baseline = false;
    for (const auto& [id, a] : arms) baseline = baseline || py::eq(get(a, "kind"), Value::string("baseline"));
    if (!baseline) problems.push_back(tag + " needs a baseline arm");
    for (const auto& [aid, a] : arms) {
        const Value kind = get(a, "kind");
        const bool known = kind.isStr() && (kind.str() == "baseline" || kind.str() == "system" || kind.str() == "ablation");
        if (!known) problems.push_back(tag + " arm " + pstr(aid) + " bad kind '" + pstr(kind) + "'");
        if (py::eq(kind, Value::string("ablation")) && (!contains(armIds, get(a, "reference")) || !get(a, "changes").truthy()))
            problems.push_back(tag + " arm " + pstr(aid) + " ablation needs an existing reference arm and non-empty changes");
    }
    const Value blinding = orEmpty(get(pre, "blinding"));
    for (const auto& k : kBlinding)
        if (!get(blinding, k).truthy()) problems.push_back(tag + " blinding missing " + k);
    const Value ss = orEmpty(get(pre, "sample_size"));
    const Value mpp = get(ss, "min_pairs_per_comparison");
    if (!isPyInt(mpp) || mpp.integer() < 1 || !isPyInt(get(ss, "seeds")))
        problems.push_back(tag + " sample_size needs integer min_pairs_per_comparison and seeds");
    const Value an = orEmpty(get(pre, "analysis"));
    for (const auto& k : kAnalysis) {
        const Value* v = an.find(k);
        if (!v || py::eq(*v, Value::string("")) || v->isNull()) problems.push_back(tag + " analysis missing " + k);
    }
    if (const Value* alpha = an.find("alpha")) {
        const bool ok = alpha->isNumber() && 0 < alpha->real() && alpha->real() < 1;
        if (!ok) problems.push_back(tag + " analysis alpha must be in (0, 1)");
    }
}

struct Sets {
    std::vector<Value> tuning, holdout;
};

Sets checkPrompts(const Value& pre, const Protocol& proto, Problems& problems) {
    const auto [tuning, holdout] = proto.promptSets(pre);
    Sets sets{iter(get(tuning, "prompts", Value::array())), iter(get(holdout, "prompts", Value::array()))};
    std::vector<std::pair<Value, std::string>> ids;                           // pid -> set name
    std::vector<std::pair<std::string, std::pair<Value, std::string>>> texts;  // normalised text -> (pid, set name)
    const std::pair<const char*, const std::vector<Value>*> order[] = {{"tuning", &sets.tuning}, {"holdout", &sets.holdout}};
    for (const auto& [name, ps] : order) {
        for (const auto& p : *ps) {
            const Value pid = get(p, "id", Value::string("?"));
            const Value text = get(p, "text", Value::string(""));
            const std::string spid = pstr(pid);
            if (py::strip(pstr(text)).empty()) {
                problems.push_back("PROTOCOL prompts " + spid + " empty text");
                continue;
            }
            auto it = std::find_if(ids.begin(), ids.end(), [&](const auto& x) { return py::eq(x.first, pid); });
            if (it != ids.end() && it->second != name)
                problems.push_back("PROTOCOL prompts " + spid + " appears in both tuning and holdout");
            else if (it != ids.end())
                problems.push_back("PROTOCOL prompts duplicate id " + spid);
            if (it == ids.end()) ids.push_back({pid, name});
            const std::string t = normText(text.isStr() ? text.str() : pstr(text));
            auto jt = std::find_if(texts.begin(), texts.end(), [&](const auto& x) { return x.first == t; });
            if (jt != texts.end() && jt->second.second != name)
                problems.push_back("PROTOCOL prompts text of " + pstr(jt->second.first) + " and " + spid + " appears in both sets");
            else if (jt != texts.end())
                problems.push_back("PROTOCOL prompts duplicate text " + pstr(jt->second.first) + " and " + spid);
            if (jt == texts.end()) texts.push_back({t, {pid, name}});
        }
    }
    const std::size_t total = sets.tuning.size() + sets.holdout.size();
    const Value cfg = get(pre, "prompts", Value::object());
    const Value minTotal = get(cfg, "min_total", Value::integer(40));
    if (static_cast<double>(total) < minTotal.num())
        problems.push_back("PROTOCOL prompts need at least " + pstr(minTotal) + " prompts, have " + std::to_string(total));
    const double frac = total ? static_cast<double>(sets.holdout.size()) / static_cast<double>(total) : 0.0;
    const Value minFrac = get(cfg, "min_holdout_fraction", Value::real(0.25));
    if (frac < minFrac.num())
        problems.push_back("PROTOCOL prompts holdout fraction " + py::fixed(frac, 2) + " below " + pstr(minFrac));
    return sets;
}

fs::path resolved(const fs::path& p) {
    std::error_code ec;
    auto r = fs::weakly_canonical(fs::absolute(p, ec), ec);
    return ec ? p.lexically_normal() : r;
}

std::string pathKey(const fs::path& p) {
    std::string s = sreg::nativeStr(p);
    if constexpr (fs::path::preferred_separator == '\\') s = py::lowerAscii(s);  // Windows paths compare case-insensitively
    return s;
}

void checkHoldoutAndLeaks(const Value& pre, long long n, const Sets& sets, const Protocol& proto, Problems& problems) {
    const fs::path hpath = join(proto.dir, get(get(pre, "prompts", Value::object()), "holdout", Value::string("")));
    const std::string actual = shaFile(hpath);
    const Value commit = get(pre, "holdout_sha256");
    if (!py::eq(commit, Value::string(actual)))
        problems.push_back("PROTOCOL holdout sha256 " + actual.substr(0, 12) + " does not match v" + std::to_string(n) +
                           " commitment " + head12(pstr(commit)));
    std::set<std::string> excluded = {pathKey(resolved(hpath))};
    for (const auto& v : proto.versions) excluded.insert(pathKey(resolved(join(proto.dir, v.entry["file"]))));
    std::vector<std::pair<std::string, std::string>> hold;
    for (const auto& p : sets.holdout) {
        const Value text = get(p, "text", Value::string(""));
        if (py::strip(pstr(text)).empty()) continue;
        hold.push_back({pstr(p["id"]), normText(text.isStr() ? text.str() : pstr(text))});
    }
    for (const auto& tp : iter(get(pre, "tuning_paths", Value::array()))) {
        const fs::path base = join(proto.root, tp);
        std::vector<fs::path> files;
        std::error_code ec;
        if (fs::is_regular_file(base, ec)) {
            files.push_back(base);
        } else if (fs::is_directory(base, ec)) {
            for (fs::recursive_directory_iterator it(base, ec), end; !ec && it != end; it.increment(ec)) {
                std::error_code e2;
                if (it->is_regular_file(e2)) files.push_back(it->path());
            }
            std::sort(files.begin(), files.end(), [](const fs::path& a, const fs::path& b) { return pathKey(a) < pathKey(b); });
        }
        for (const auto& f : files) {
            if (excluded.count(pathKey(resolved(f)))) continue;
            const auto raw = py::readText(f);
            if (!raw) continue;
            const std::string flat = normText(*raw);
            const std::string rel = utf8(f.lexically_relative(proto.root));
            for (const auto& [pid, text] : hold) {
                if (searchWord(*raw, pid))
                    problems.push_back("PROTOCOL leak " + rel + " references holdout prompt " + pid);
                else if (!text.empty() && flat.find(text) != std::string::npos)
                    problems.push_back("PROTOCOL leak " + rel + " contains the text of holdout prompt " + pid);
            }
        }
    }
}

std::vector<Value> frozenVersions(const Protocol& proto) {
    std::vector<Value> out;
    for (const auto& v : proto.versions)
        if (py::eq(get(v.entry, "status"), Value::string("frozen"))) out.push_back(Value::integer(v.n));
    return out;
}

Value checkHuman(const Protocol& proto, Problems& problems) {
    const Value he = load(proto.dir / "human-evidence.json");
    const Value studies = get(he, "studies", Value::array());
    const Value status = get(he, "status");
    if (!py::eq(get(he, "schema"), Value::string("midigenesis.human-evidence")))
        problems.push_back("PROTOCOL human-evidence bad schema");
    if (py::eq(status, Value::string("pending"))) {
        if (studies.truthy()) problems.push_back("PROTOCOL human-evidence status pending but studies are present");
    } else if (py::eq(status, Value::string("collected"))) {
        if (!studies.truthy()) problems.push_back("PROTOCOL human-evidence status collected without studies");
    } else {
        problems.push_back("PROTOCOL human-evidence bad status '" + pstr(status) + "'");
    }
    const auto frozen = frozenVersions(proto);
    for (const auto& s : iter(studies)) {
        if (!py::eq(get(s, "provenance"), Value::string("owner-run")))
            problems.push_back("PROTOCOL human-evidence study " + pstr(get(s, "id")) + " provenance must be owner-run, got '" +
                               pstr(get(s, "provenance")) + "'");
        if (!contains(frozen, get(s, "preregistration_version")))
            problems.push_back("PROTOCOL human-evidence study " + pstr(get(s, "id")) + " must cite a frozen preregistration version");
    }
    return he;
}

void checkHumanStudy(const Protocol& proto, const Value& he, Problems& problems) {
    const fs::path path = proto.dir / "human-study" / "status.json";
    std::error_code ec;
    if (!fs::is_regular_file(path, ec)) return;
    const Value st = load(path);
    const Value status = get(st, "status");
    if (!py::eq(get(st, "schema"), Value::string("midigenesis.human-study-status")))
        problems.push_back("PROTOCOL human-study status bad schema");
    const bool known = status.isStr() && (status.str() == "owner-blocked" || status.str() == "ready" || status.str() == "collected");
    if (!known) {
        problems.push_back("PROTOCOL human-study status bad status '" + pstr(status) + "'");
        return;
    }
    const Value zero = Value::integer(0);
    if (status.str() != "collected") {
        if (!py::eq(get(st, "participants", zero), zero) || !py::eq(get(st, "ratings", zero), zero) || get(st, "results").truthy())
            problems.push_back("PROTOCOL human-study status '" + status.str() +
                               "' must report 0 participants, 0 ratings and no results");
    }
    const Value heStatus = get(he, "status");
    if (status.str() == "collected" && !py::eq(heStatus, Value::string("collected")))
        problems.push_back("PROTOCOL human-study status 'collected' but human-evidence is not collected (owner-run studies only)");
    if (py::eq(heStatus, Value::string("pending")) && status.str() == "collected")
        problems.push_back("PROTOCOL human-study status contradicts pending human evidence");
}

Problems runCheck(const Protocol& proto) {
    Problems problems;
    if (!py::eq(get(proto.index, "schema"), Value::string("midigenesis.protocol-index")))
        problems.push_back("PROTOCOL index bad schema");
    if (proto.versions.empty()) {
        problems.push_back("PROTOCOL index has no versions");
        return problems;
    }
    const auto order = proto.sorted();
    for (const auto* v : order) checkVersion(v->n, v->entry, v->pre, proto, problems);
    const long long latestN = proto.latestN();
    const Sets sets = checkPrompts(proto.latest(), proto, problems);
    for (const auto* v : order)
        if (py::eq(get(v->entry, "status"), Value::string("frozen")) || v->n == latestN)
            checkHoldoutAndLeaks(v->pre, v->n, sets, proto, problems);
    const Value he = checkHuman(proto, problems);
    checkHumanStudy(proto, he, problems);
    return problems;
}

int cmdCheck(const fs::path& root) {
    const Protocol proto(root);
    const auto problems = runCheck(proto);
    for (const auto& p : problems) std::cout << p << "\n";
    if (!problems.empty()) {
        std::cout << problems.size() << " protocol problem(s)\n";
        return kExitDefects;
    }
    std::vector<long long> frozen;
    for (const auto& v : frozenVersions(proto)) frozen.push_back(v.integer());
    const auto [tuning, holdout] = proto.promptSets(proto.latest());
    const Value he = load(proto.dir / "human-evidence.json");
    std::cout << "protocol clean (" << proto.versions.size() << " version(s), frozen " << py::reprIntList(frozen) << ", "
              << tuning["prompts"].size() << " tuning + " << holdout["prompts"].size() << " holdout prompts, human evidence "
              << pstr(get(he, "status")) << ")\n";
    return kExitOk;
}

std::string utcNow() {
    const std::time_t t = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y-%m-%dT%H:%M:%SZ", std::gmtime(&t));
    return buf;
}

int cmdFreeze(const fs::path& root, long long version, const std::string& by) {
    const Protocol proto(root);
    const auto* v = proto.findValue(Value::integer(version));
    if (!v) {
        std::cout << "REFUSED version " << version << " not in index\n";
        return kExitDefects;
    }
    if (py::eq(get(v->entry, "status"), Value::string("frozen"))) {
        std::cout << "REFUSED version " << version << " already frozen; create a new version\n";
        return kExitDefects;
    }
    const auto problems = runCheck(proto);
    if (!problems.empty()) {
        for (const auto& p : problems) std::cout << p << "\n";
        std::cout << "REFUSED version " << version << " fails check\n";
        return kExitDefects;
    }
    const fs::path idxPath = proto.dir / "index.json";
    Value idx = load(idxPath);
    for (auto& e : idx["versions"].items()) {
        if (!py::eq(e["version"], Value::integer(version))) continue;
        e.set("status", Value::string("frozen"));
        e.set("sha256", Value::string(shaFile(join(proto.dir, e["file"]))));
        e.set("frozen_utc", Value::string(utcNow()));
        e.set("frozen_by", Value::string(by));
    }
    py::writeText(idxPath, py::dumps(idx, 2, true) + "\n");
    std::cout << "frozen version " << version << "\n";
    return kExitOk;
}

int cmdManifest(const fs::path& root, const fs::path& path) {
    const Protocol proto(root);
    const Value m = load(path);
    Problems problems;
    if (!py::eq(get(m, "schema"), Value::string("midigenesis.repro-manifest")))
        problems.push_back("MANIFEST schema must be midigenesis.repro-manifest");
    for (const char* f : {"source_revision", "preregistration_version", "arm", "prompt_id", "seed", "engine_versions",
                          "metric_registry_version", "outputs"})
        if (!m.contains(f)) problems.push_back(std::string("MANIFEST ") + f + " missing");
    static const std::regex hex40("[0-9a-f]{40}"), hex64("[0-9a-f]{64}");
    if (m.contains("source_revision") && !regutil::matchDollar(hex40, pstr(m["source_revision"])))
        problems.push_back("MANIFEST source_revision must be a 40-hex commit id");
    const Value pv = get(m, "preregistration_version");
    const Version* entry = proto.findValue(pv);
    if (m.contains("preregistration_version") && (!entry || !py::eq(get(entry->entry, "status"), Value::string("frozen"))))
        problems.push_back("MANIFEST preregistration_version " + pstr(pv) + " is not a frozen version");
    if (entry && m.contains("arm")) {
        std::vector<Value> armIds;
        for (const auto& a : iter(get(entry->pre, "arms", Value::array()))) armIds.push_back(get(a, "id"));
        if (!contains(armIds, m["arm"])) problems.push_back("MANIFEST arm " + pstr(m["arm"]) + " not defined in v" + pstr(pv));
    } else if (!entry && m.contains("arm")) {
        problems.push_back("MANIFEST arm " + pstr(m["arm"]) + " cannot be resolved without a frozen version");
    }
    if (m.contains("prompt_id")) {
        const auto [tuning, holdout] = proto.promptSets(proto.latest());
        std::vector<Value> ids;
        for (const auto& p : tuning["prompts"].items()) ids.push_back(p["id"]);
        for (const auto& p : holdout["prompts"].items()) ids.push_back(p["id"]);
        if (!contains(ids, m["prompt_id"])) problems.push_back("MANIFEST prompt_id " + pstr(m["prompt_id"]) + " unknown");
    }
    if (m.contains("seed") && !m["seed"].isInt()) problems.push_back("MANIFEST seed must be an integer");
    if (m.contains("engine_versions") && (!m["engine_versions"].isObj() || !m["engine_versions"].truthy()))
        problems.push_back("MANIFEST engine_versions must be a non-empty object");
    const Value outputs = get(m, "outputs", Value::array());
    std::size_t i = 0;
    for (const auto& o : iter(outputs.truthy() ? outputs : Value::array())) {
        if (!get(o, "path").truthy() || !regutil::matchDollar(hex64, pstr(get(o, "sha256", Value::string("")))))
            problems.push_back("MANIFEST outputs[" + std::to_string(i) + "] needs path and a 64-hex sha256");
        ++i;
    }
    for (const auto& p : problems) std::cout << p << "\n";
    if (!problems.empty()) return kExitDefects;
    std::cout << "manifest valid (" << utf8(path.filename()) << ")\n";
    return kExitOk;
}

int usage(const std::string& msg) {
    std::cerr << "usage: mg_repo_check protocol {check,freeze,manifest} ...\n"
              << "mg_repo_check protocol: error: " << msg << "\n";
    return kExitError;
}

// ---- planted cases (the former tests/scripts/test_protocol_check.py)

struct Tree {
    fs::path root;
    void write(std::string_view rel, std::string_view text) const { py::writeText(root / pathFromUtf8(rel), text); }
    Value readJson(std::string_view rel) const { return *py::loads(*py::readText(root / pathFromUtf8(rel))); }
};

const char* kP = "docs/lab/engineering/protocol/";

Value prompts(const std::string& set, int start, int n) {
    Value doc = Value::object();
    doc.set("schema", Value::string("midigenesis.prompts"));
    doc.set("set", Value::string(set));
    Value list = Value::array();
    for (int i = start; i < start + n; ++i) {
        Value p = Value::object();
        p.set("id", Value::string("P" + regutil::pad3(i)));
        p.set("text", Value::string("original prompt number " + std::to_string(i) + " in a calm modal mood"));
        list.push(std::move(p));
    }
    doc.set("prompts", std::move(list));
    return doc;
}

std::string promptsText(const std::string& set, int start, int n) { return py::dumps(prompts(set, start, n), 2); }

Value js(std::string_view text) { return *py::loads(text); }

const char* kPrereg = R"({
 "schema": "midigenesis.preregistration", "version": 1, "predecessor": null, "rationale": "initial",
 "hypotheses": [{"id": "H1", "statement": "A1 improves cadence strength over A0", "outcomes": ["O1"]}],
 "outcomes": [{"id": "O1", "kind": "metric", "metric": "harmony.cadence_strength", "primary": true, "direction": "higher"},
              {"id": "O2", "kind": "human", "scale": "R1", "primary": false}],
 "human_scales": [{"id": "R1", "question": "How coherent is the piece?", "levels": 7}],
 "arms": [{"id": "A0", "kind": "baseline", "description": "reference"},
          {"id": "A1", "kind": "system", "description": "full"},
          {"id": "A2", "kind": "ablation", "reference": "A1", "changes": ["no critique"], "description": "ablation"}],
 "blinding": {"anonymisation": "random codes", "ordering": "randomised per rater", "renderer": "fixed"},
 "sample_size": {"min_pairs_per_comparison": 30, "seeds": 3},
 "analysis": {"test": "wilcoxon signed-rank", "alpha": 0.05, "correction": "holm", "effect_size": "rank-biserial", "bootstrap_resamples": 10000},
 "prompts": {"tuning": "prompts/tuning.json", "holdout": "prompts/holdout.json", "min_total": 40, "min_holdout_fraction": 0.25},
 "holdout_sha256": "",
 "tuning_paths": ["docs/lab/engineering/protocol/tuning"]
})";

int run(const Context& ctx);

Value basePrereg(const Tree& t) {
    Value pre = js(kPrereg);
    const auto text = py::readText(t.root / pathFromUtf8(std::string(kP) + "prompts/holdout.json"));
    pre.set("holdout_sha256", Value::string(mg::sha256Hex(std::string(text ? *text : std::string()))));
    return pre;
}

void writePrereg(const Tree& t, const Value& pre, int n = 1) {
    t.write(std::string(kP) + "preregistration-v" + std::to_string(n) + ".json", py::dumps(pre, 2));
}

// setUp(): the clean tree with version 1 frozen by the checker itself.
void setUp(const Tree& t) {
    t.write("docs/metrics/metric-registry.json",
            R"({"metrics": [{"id": "harmony.cadence_strength"}, {"id": "melody.stepwise_ratio"}]})");
    t.write(std::string(kP) + "prompts/tuning.json", promptsText("tuning", 1, 30));
    t.write(std::string(kP) + "prompts/holdout.json", promptsText("holdout", 31, 10));
    t.write(std::string(kP) + "tuning/notes.md", "tuning notes for P001 only\n");
    t.write(std::string(kP) + "human-evidence.json",
            R"({"schema": "midigenesis.human-evidence", "status": "pending", "studies": []})");
    writePrereg(t, basePrereg(t));
    t.write(std::string(kP) + "index.json",
            R"({"schema": "midigenesis.protocol-index", "version": 1, "versions": [{"version": 1, "file": "preregistration-v1.json", "status": "draft"}]})");
    (void)runCaptured(run, Context{t.root, std::nullopt, {"freeze", "1", "--by", "test"}});
}

void addVersion2(const Tree& t, const std::function<void(Value&)>& override) {
    Value v2 = basePrereg(t);
    v2.set("version", Value::integer(2));
    v2.set("predecessor", Value::integer(1));
    v2.set("rationale", Value::string("amendment"));
    override(v2);
    writePrereg(t, v2, 2);
    Value idx = t.readJson(std::string(kP) + "index.json");
    idx["versions"].push(js(R"({"version": 2, "file": "preregistration-v2.json", "status": "draft"})"));
    t.write(std::string(kP) + "index.json", py::dumps(idx));
}

void studyStatus(const Tree& t, const std::function<void(Value&)>& fields) {
    Value st = js(R"({"schema": "midigenesis.human-study-status", "status": "owner-blocked", "participants": 0, "ratings": 0})");
    fields(st);
    t.write(std::string(kP) + "human-study/status.json", py::dumps(st));
}

const char* kGoodManifest =
    R"({"schema": "midigenesis.repro-manifest", "source_revision": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", "preregistration_version": 1, "arm": "A1", "prompt_id": "P001", "seed": 1, "engine_versions": {"core": "1"}, "metric_registry_version": 1, "outputs": [{"path": "a.mid", "sha256": "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"}]})";

struct PCase {
    std::string name;
    std::function<void(const Tree&)> edit;
    std::vector<std::string> args;  // "{case}" stands for the case root
    int exit = kExitDefects;
    std::vector<std::string> needles;
};

std::vector<PCase> cases() {
    const std::vector<std::string> check = {"check"};
    const std::vector<std::string> manifest = {"manifest", "{case}/m.json"};
    auto none = [](const Tree&) {};
    return {
        {"clean_passes", none, check, kExitOk, {"protocol clean"}},
        {"freeze_refuses_frozen", none, {"freeze", "1"}, kExitDefects, {"REFUSED", "already frozen"}},
        {"1_edited_frozen_version",
         [](const Tree& t) {
             Value pre = basePrereg(t);
             pre.set("rationale", Value::string("changed after freezing"));
             writePrereg(t, pre);
         },
         check, kExitDefects, {"PROTOCOL v1", "frozen", "sha256"}},
        {"2_holdout_hash_mismatch",
         [](const Tree& t) {
             Value h = prompts("holdout", 31, 10);
             h["prompts"].at(0).set("text", Value::string("a different original prompt in a bright major mood"));
             t.write(std::string(kP) + "prompts/holdout.json", py::dumps(h, 2));
         },
         check, kExitDefects, {"holdout", "sha256"}},
        {"3a_holdout_id_leak", [](const Tree& t) { t.write(std::string(kP) + "tuning/leak.md", "we tuned on P035 by mistake\n"); },
         check, kExitDefects, {"leak", "docs/lab/engineering/protocol/tuning/leak.md", "P035"}},
        {"3b_holdout_text_leak",
         [](const Tree& t) { t.write(std::string(kP) + "tuning/leak2.md", "Original   Prompt number 33 in a calm modal mood\n"); },
         check, kExitDefects, {"leak", "docs/lab/engineering/protocol/tuning/leak2.md"}},
        {"4_unknown_outcome_metric",
         [](const Tree& t) {
             addVersion2(t, [](Value& v) {
                 v.set("outcomes", js(R"([{"id": "O1", "kind": "metric", "metric": "nope.metric", "primary": true}])"));
             });
         },
         check, kExitDefects, {"v2", "nope.metric"}},
        {"5a_overlap_by_id",
         [](const Tree& t) {
             Value p = prompts("tuning", 1, 30);
             p["prompts"].at(0).set("id", Value::string("P031"));
             t.write(std::string(kP) + "prompts/tuning.json", py::dumps(p, 2));
         },
         check, kExitDefects, {"P031", "both"}},
        {"5b_overlap_by_text",
         [](const Tree& t) {
             Value p = prompts("tuning", 1, 30);
             p["prompts"].at(0).set("text", Value::string("ORIGINAL prompt number 31  in a calm modal mood"));
             t.write(std::string(kP) + "prompts/tuning.json", py::dumps(p, 2));
         },
         check, kExitDefects, {"text", "both"}},
        {"6_incomplete_manifest",
         [](const Tree& t) {
             Value m = js(kGoodManifest);
             m.erase("metric_registry_version");
             m.set("outputs", Value::array());
             t.write("m.json", py::dumps(m));
         },
         manifest, kExitDefects, {"MANIFEST", "metric_registry_version"}},
        {"6b_manifest_unfrozen_or_unknown",
         [](const Tree& t) {
             t.write("m.json",
                     R"({"schema": "midigenesis.repro-manifest", "source_revision": "xyz", "preregistration_version": 9, "arm": "A9", "prompt_id": "P999", "seed": "1", "engine_versions": {}, "metric_registry_version": 1, "outputs": [{"path": "a.mid"}]})");
         },
         manifest, kExitDefects, {"source_revision", "preregistration_version", "arm", "prompt_id", "seed", "sha256"}},
        {"6c_valid_manifest", [](const Tree& t) { t.write("m.json", kGoodManifest); }, manifest, kExitOk, {"manifest valid"}},
        {"7a_machine_human_evidence",
         [](const Tree& t) {
             t.write(std::string(kP) + "human-evidence.json",
                     R"({"schema": "midigenesis.human-evidence", "status": "collected", "studies": [{"id": "S1", "provenance": "model-generated", "raters": 20, "results": {}}]})");
         },
         check, kExitDefects, {"human-evidence", "owner-run"}},
        {"7b_pending_with_results",
         [](const Tree& t) {
             t.write(std::string(kP) + "human-evidence.json",
                     R"({"schema": "midigenesis.human-evidence", "status": "pending", "studies": [{"id": "S1", "provenance": "owner-run", "raters": 20, "results": {}}]})");
         },
         check, kExitDefects, {"human-evidence", "pending"}},
        {"study_status_blocked_passes", [](const Tree& t) { studyStatus(t, [](Value&) {}); }, check, kExitOk, {"protocol clean"}},
        {"study_status_blocked_with_data",
         [](const Tree& t) {
             studyStatus(t, [](Value& s) {
                 s.set("participants", Value::integer(12));
                 s.set("ratings", Value::integer(480));
             });
         },
         check, kExitDefects, {"human-study", "0 participants"}},
        {"study_status_blocked_with_results",
         [](const Tree& t) { studyStatus(t, [](Value& s) { s.set("results", js(R"({"A1 vs A0": {"p": 0.01}})")); }); }, check,
         kExitDefects, {"human-study", "no results"}},
        {"study_status_collected_while_pending",
         [](const Tree& t) {
             studyStatus(t, [](Value& s) {
                 s.set("status", Value::string("collected"));
                 s.set("participants", Value::integer(10));
                 s.set("ratings", Value::integer(100));
             });
         },
         check, kExitDefects, {"human-study", "pending"}},
        {"study_status_bad_value", [](const Tree& t) { studyStatus(t, [](Value& s) { s.set("status", Value::string("done")); }); },
         check, kExitDefects, {"human-study", "bad status"}},
        {"ablation_needs_reference_and_changes",
         [](const Tree& t) {
             addVersion2(t, [](Value& v) {
                 v.set("arms", js(R"([{"id": "A0", "kind": "baseline"}, {"id": "A2", "kind": "ablation", "changes": []}])"));
             });
         },
         check, kExitDefects, {"v2", "A2"}},
        {"holdout_fraction_too_small",
         [](const Tree& t) {
             t.write(std::string(kP) + "prompts/tuning.json", promptsText("tuning", 1, 40));
             t.write(std::string(kP) + "prompts/holdout.json", promptsText("holdout", 41, 5));
         },
         check, kExitDefects, {"fraction"}},
        {"too_few_prompts", [](const Tree& t) { t.write(std::string(kP) + "prompts/tuning.json", promptsText("tuning", 1, 20)); },
         check, kExitDefects, {"at least 40"}},
        {"empty_prompt",
         [](const Tree& t) {
             Value p = prompts("tuning", 1, 30);
             p["prompts"].at(3).set("text", Value::string("  "));
             t.write(std::string(kP) + "prompts/tuning.json", py::dumps(p, 2));
         },
         check, kExitDefects, {"P004", "empty"}},
        {"new_version_needs_predecessor_and_rationale",
         [](const Tree& t) {
             addVersion2(t, [](Value& v) {
                 v.set("predecessor", Value());
                 v.set("rationale", Value::string(""));
             });
         },
         check, kExitDefects, {"v2", "predecessor", "rationale"}},
        {"missing_analysis_field",
         [](const Tree& t) {
             addVersion2(t, [](Value& v) {
                 Value a = v["analysis"];
                 a.erase("correction");
                 v.set("analysis", a);
             });
         },
         check, kExitDefects, {"v2", "correction"}},
    };
}

std::vector<std::string> expand(const std::vector<std::string>& args, const fs::path& root) {
    std::vector<std::string> out;
    for (const auto& a : args) out.push_back(py::replaceAll(a, "{case}", utf8(root)));
    return out;
}

std::string argsJson(const std::vector<std::string>& args) {
    Value a = Value::array();
    for (const auto& x : args) a.push(Value::string(x));
    return py::dumps(a) + "\n";
}

int plant(const fs::path& out) {
    int n = 0;
    std::error_code ec;
    for (const auto& c : cases()) {
        const Tree t{out / c.name};
        fs::remove_all(t.root, ec);
        setUp(t);
        c.edit(t);
        notetext::writeFile(t.root, "args.json", argsJson(c.args));
        ++n;
    }
    // Two parity-only cases: freezing a clean draft version 2, and a tree without the protocol index.
    {
        const Tree t{out / "freeze_clean_draft_v2"};
        fs::remove_all(t.root, ec);
        setUp(t);
        addVersion2(t, [](Value&) {});
        notetext::writeFile(t.root, "args.json", argsJson({"freeze", "2", "--by", "parity"}));
        ++n;
    }
    {
        const Tree t{out / "missing_index"};
        fs::remove_all(t.root, ec);
        setUp(t);
        fs::remove(t.root / pathFromUtf8(std::string(kP) + "index.json"), ec);
        notetext::writeFile(t.root, "args.json", argsJson({"check"}));
        ++n;
    }
    std::cout << "protocol plant: " << n << " cases written\n";
    return kExitOk;
}

int run(const Context& ctx) {
    const auto& a = ctx.args;
    if (auto out = notetext::option(a, "--plant")) return plant(pathFromUtf8(*out));
    if (a.empty()) return usage("the following arguments are required: cmd");
    const std::string& cmd = a[0];
    try {
        if (cmd == "check") {
            if (a.size() != 1) return usage("unrecognized arguments: " + a[1]);
            return cmdCheck(ctx.root);
        }
        if (cmd == "freeze") {
            std::optional<std::string> version;
            std::string by = "unspecified";
            for (std::size_t i = 1; i < a.size(); ++i) {
                if (a[i] == "--by") {
                    if (i + 1 >= a.size()) return usage("argument --by: expected one argument");
                    by = a[++i];
                } else if (!version) {
                    version = a[i];
                } else {
                    return usage("unrecognized arguments: " + a[i]);
                }
            }
            if (!version) return usage("the following arguments are required: version");
            const auto n = py::parseInt(*version);
            if (!n) return usage("argument version: invalid int value: '" + *version + "'");
            return cmdFreeze(ctx.root, *n, by);
        }
        if (cmd == "manifest") {
            if (a.size() < 2) return usage("the following arguments are required: file");
            if (a.size() > 2) return usage("unrecognized arguments: " + a[2]);
            return cmdManifest(ctx.root, pathFromUtf8(a[1]));
        }
        return usage("argument cmd: invalid choice: '" + cmd + "' (choose from check, freeze, manifest)");
    } catch (const ProtocolError& e) {
        std::cout << "error: " << e.what() << "\n";
        return kExitError;
    } catch (const py::Error& e) {
        std::cout << "error: malformed protocol data: " << e.what() << "\n";
        return kExitError;
    }
}

void selfTest(Cases& cs, const Context& ctx) {
    const auto live = runCaptured(run, Context{ctx.root, std::nullopt, {"check"}});
    cs.expect("live tree", live.exit == kExitOk && live.contains("protocol clean"),
              live.lines.empty() ? "no output" : live.lines.front());
    std::size_t passed = 0;
    const auto all = cases();
    for (const auto& c : all) {
        TempTree tmp("mg_protocol");
        const Tree t{tmp.root()};
        setUp(t);
        c.edit(t);
        const auto o = runCaptured(run, Context{t.root, std::nullopt, expand(c.args, t.root)});
        bool ok = o.exit == c.exit;
        for (const auto& n : c.needles) ok = ok && o.contains(n);
        if (ok) {
            ++passed;
        } else {
            std::cout << "FAIL " << c.name << ": exit " << o.exit << ", expected " << c.exit << "\n";
            for (const auto& l : o.lines) std::cout << "  | " << l << "\n";
        }
        cs.expect(c.name, ok, "exit " + std::to_string(o.exit));
    }
    // Error exits: a missing index and malformed data are input errors (2), as before.
    {
        TempTree tmp("mg_protocol");
        const Tree t{tmp.root()};
        setUp(t);
        fs::remove(t.root / pathFromUtf8(std::string(kP) + "index.json"));
        const auto o = runCaptured(run, Context{t.root, std::nullopt, {"check"}});
        cs.expect("missing index exits 2", o.exit == kExitError && o.contains("error: cannot read"), "exit " + std::to_string(o.exit));
    }
    std::cout << "protocol selftest: " << passed << "/" << all.size() << " cases passed\n";
    cs.expect("count", all.size() == 25, "expected 25 planted cases");
}

}  // namespace

MG_REPO_CHECK(protocol, "protocol", "experimental protocol check (MG-145)", run, selfTest);

}  // namespace mg::repo_check
