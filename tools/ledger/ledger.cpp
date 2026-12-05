// Ledger library (MG-837, R6-261). See ledger.h. Every rule follows scripts/ledger.py; comments name the function.
#include "ledger.h"

#include "pyfmt.h"
#include "text.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <set>
#include <system_error>

namespace mgledger {

fs::path pathFromUtf8(const std::string& s) {
    return fs::path(std::u8string(s.begin(), s.end()));
}

std::string pathToUtf8(const fs::path& p) {
    std::u8string u = p.u8string();
    return std::string(u.begin(), u.end());
}

namespace {

std::optional<std::string> env(const char* name) {
    const char* v = std::getenv(name);  // NOLINT(concurrency-mt-unsafe): read once at start
    if (!v) return std::nullopt;
    return std::string(v);
}

long long toLL(const Value& v) {
    if (v.kind == Value::Kind::Bool) return v.b ? 1 : 0;
    long long x = std::strtoll(v.text.c_str(), nullptr, 10);
    return x;
}

bool isIntLike(const Value& v) {
    return v.kind == Value::Kind::Int || v.kind == Value::Kind::Bool;  // isinstance(x, int): bool is an int
}

// Python str.splitlines boundaries after universal newlines: \n \v \f \x1c \x1d \x1e U+0085 U+2028 U+2029
std::vector<std::string> splitLines(const std::string& s) {
    std::vector<std::string> out;
    std::string cur;
    size_t i = 0;
    auto flush = [&] {
        out.push_back(cur);
        cur.clear();
    };
    while (i < s.size()) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c == '\n' || c == 0x0B || c == 0x0C || c == 0x1C || c == 0x1D || c == 0x1E) {
            flush();
            ++i;
            continue;
        }
        if (c == 0xC2 && i + 1 < s.size() && static_cast<unsigned char>(s[i + 1]) == 0x85) {
            flush();
            i += 2;
            continue;
        }
        if (c == 0xE2 && i + 2 < s.size() && static_cast<unsigned char>(s[i + 1]) == 0x80 &&
            (static_cast<unsigned char>(s[i + 2]) == 0xA8 || static_cast<unsigned char>(s[i + 2]) == 0xA9)) {
            flush();
            i += 3;
            continue;
        }
        cur.push_back(s[i]);
        ++i;
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

std::string stripUtf8(const std::string& s) {
    return u32ToWtf8(pyStrip(wtf8ToU32(s)));
}

bool startsWith(const std::string& s, const std::string& p) {
    return s.size() >= p.size() && s.compare(0, p.size(), p) == 0;
}

bool isLowerSlugChar(char c) {
    return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
}

const std::string kDash = "\xE2\x80\x94";  // U+2014 EM DASH

}  // namespace

std::optional<Paths> resolvePaths(const std::optional<fs::path>& rootOpt) {
    std::error_code ec;
    fs::path root;
    if (rootOpt) {
        root = fs::absolute(*rootOpt, ec);
    } else {
        fs::path cur = fs::current_path(ec);
        for (;;) {
            if (fs::exists(cur / ".git", ec)) {
                root = cur;
                break;
            }
            fs::path parent = cur.parent_path();
            if (parent.empty() || parent == cur) return std::nullopt;
            cur = parent;
        }
    }
    fs::path canon = fs::weakly_canonical(root, ec);
    if (!ec) root = canon;
    Paths p;
    p.root = root;
    auto l = env("MG_LEDGER_PATH");
    p.ledger = l ? pathFromUtf8(*l) : root / pathFromUtf8(kLedgerRel);
    auto s = env("MG_PLAN_PATH");
    p.spec = s ? pathFromUtf8(*s) : root / "docs" / "lab" / "engineering" / "autocreator.md";
    auto m = env("MG_ID_MAP_PATH");
    p.idMap = (m && !m->empty()) ? pathFromUtf8(*m)
                                 : root / "docs" / "lab" / "engineering" / "rounds" / "round6" / "id-map.json";
    return p;
}

namespace {
std::string slashes(const std::string& s) {
    std::string out = s;
    for (char& c : out)
        if (c == '\\') c = '/';
    return out;
}
}  // namespace

bool isEvidencePath(const std::string& recorded) {
    const std::string s = slashes(recorded);
    return s.rfind(kLegacyEvidencePrefix, 0) == 0 || s.rfind(std::string(kEvidenceRel) + "/", 0) == 0;
}

fs::path resolveRecorded(const fs::path& root, const std::string& recorded) {
    const std::string s = slashes(recorded);
    const std::string legacy = kLegacyEvidencePrefix;
    if (s.rfind(legacy, 0) == 0) return root / pathFromUtf8(kEvidenceRel) / pathFromUtf8(s.substr(legacy.size()));
    return root / pathFromUtf8(recorded);  // an absolute recorded path replaces root
}

LoadedLedger loadLedger(const fs::path& p) {
    auto bytes = readFileBytes(p);
    if (!bytes) throw PythonError("FileNotFoundError: " + pathToUtf8(p));
    if (!decodeUtf8Strict(*bytes)) throw PythonError("UnicodeDecodeError: ledger is not UTF-8");
    LoadedLedger out;
    size_t nl = bytes->find('\n');
    out.crlf = nl != std::string::npos && nl > 0 && (*bytes)[nl - 1] == '\r';
    try {
        out.doc = parse(*bytes);
    } catch (const ParseError& e) {
        throw PythonError(std::string("JSONDecodeError: ") + e.what());
    }
    return out;
}

std::string serializeLedger(const Value& doc, bool crlf) {
    std::string s = dumpIndent2(doc) + "\n";
    if (!crlf) return s;
    std::string out;
    out.reserve(s.size() + s.size() / 16);
    for (char c : s) {
        if (c == '\n') out += "\r\n";
        else out.push_back(c);
    }
    return out;
}

void saveLedger(const fs::path& ledger, Value& doc, bool crlf, const std::string& now) {
    doc.set("updated_utc", Value::str(now));
    fs::path tmp = ledger;
    tmp.replace_extension(".json.tmp");
    if (!writeFileBytes(tmp, serializeLedger(doc, crlf))) throw PythonError("OSError: cannot write " + pathToUtf8(tmp));
    std::error_code ec;
    fs::rename(tmp, ledger, ec);
    if (ec) throw PythonError("OSError: cannot replace " + pathToUtf8(ledger));
}

std::string pyPathStr(const std::string& s) {
    const char sep = static_cast<char>(fs::path::preferred_separator);
    std::string in = s;
    for (char& c : in)
        if (c == '/' || c == '\\') c = (c == '\\' && sep == '/') ? c : sep;
    // split, drop "." and empty components (keeping a leading separator pair for UNC names)
    std::string lead;
    size_t i = 0;
    if (in.size() >= 2 && in[0] == sep && in[1] == sep && sep != '/') {
        lead = std::string(2, sep);
        i = 2;
    } else if (!in.empty() && in[0] == sep) {
        lead = std::string(1, sep);
        i = 1;
    }
    std::vector<std::string> parts;
    std::string cur;
    for (; i <= in.size(); ++i) {
        if (i == in.size() || in[i] == sep) {
            if (!cur.empty() && cur != ".") parts.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(in[i]);
        }
    }
    std::string out = lead;
    for (size_t k = 0; k < parts.size(); ++k) {
        if (k) out.push_back(sep);
        out += parts[k];
        // a drive "C:" keeps its root separator
        if (k == 0 && lead.empty() && parts[k].size() == 2 && parts[k][1] == ':' && sep != '/' && s.size() > 2 &&
            (s[2] == '/' || s[2] == '\\') && parts.size() == 1)
            out.push_back(sep);
    }
    if (out.empty()) out = ".";
    return out;
}

// --- parse_spec -------------------------------------------------------------------------------------------------

std::vector<PlanFeature> parseSpec(const Paths& paths) {
    const fs::path archive = paths.root / "docs" / "lab" / "engineering" / "rounds" / "archive";
    std::vector<std::pair<fs::path, bool>> docs = {  // (path, required)
        {archive / "autocreator-round1.md", true}, {archive / "autocreator-round2.md", true},
        {archive / "autocreator-round3.md", false}, {archive / "autocreator-round4.md", false},
        {archive / "autocreator-round5.md", false}, {paths.spec, true}};
    std::string text;
    bool first = true;
    for (const auto& [p, required] : docs) {
        std::error_code ec;
        if (!required && !fs::is_regular_file(p, ec)) continue;
        auto bytes = readFileBytes(p);
        if (!bytes || fs::is_directory(p, ec)) throw PythonError("FileNotFoundError: " + pathToUtf8(p));
        if (!decodeUtf8Strict(*bytes)) throw PythonError("UnicodeDecodeError: " + pathToUtf8(p));
        if (!first) text.push_back('\n');
        first = false;
        text += universalNewlines(*bytes);
    }
    std::vector<PlanFeature> feats;
    const std::string phase = "### Phase " + kDash + " ";
    const std::string head = "#### MG-";
    const std::string dep = "**Dependency:** ";
    const std::string slug = ". **Spec slug:** ";
    const std::string scope = ". **Scope:** ";
    const std::string accept = " **Acceptance:** ";
    std::optional<std::string> curPhase;
    for (const std::string& line : splitLines(text)) {
        if (startsWith(line, phase) && line.size() > phase.size()) {
            curPhase = stripUtf8(line.substr(phase.size()));
            continue;
        }
        if (startsWith(line, head)) {
            // ^#### (MG-\d{3}) — (.+)$
            size_t i = head.size();
            if (line.size() >= i + 3 && isPyDigit(static_cast<unsigned char>(line[i])) &&
                isPyDigit(static_cast<unsigned char>(line[i + 1])) && isPyDigit(static_cast<unsigned char>(line[i + 2]))) {
                std::string rest = line.substr(i + 3);
                std::string sep = " " + kDash + " ";
                if (startsWith(rest, sep) && rest.size() > sep.size()) {
                    PlanFeature f;
                    f.id = line.substr(5, 6);
                    f.name = stripUtf8(rest.substr(sep.size()));
                    f.phase = curPhase;
                    feats.push_back(f);
                    continue;
                }
            }
        }
        if (startsWith(line, dep) && !feats.empty()) {
            // ^\*\*Dependency:\*\* ([^.]+)\. \*\*Spec slug:\*\* ([a-z0-9-]+)\. \*\*Scope:\*\* (.+?) \*\*Acceptance:\*\* (.+)$
            size_t g1 = dep.size();
            size_t dot = line.find('.', g1);
            if (dot == std::string::npos || dot == g1) continue;
            if (line.compare(dot, slug.size(), slug) != 0) continue;
            size_t s = dot + slug.size();
            size_t e = s;
            while (e < line.size() && isLowerSlugChar(line[e])) ++e;
            if (e == s || line.compare(e, scope.size(), scope) != 0) continue;
            size_t sc = e + scope.size();
            bool ok = false;
            size_t ap = std::string::npos;
            for (size_t p = line.find(accept, sc + 1); p != std::string::npos; p = line.find(accept, p + 1)) {
                if (p + accept.size() < line.size()) {
                    ok = true;
                    ap = p;
                    break;
                }
            }
            if (!ok) continue;
            std::string d = stripUtf8(line.substr(g1, dot - g1));
            PlanFeature& f = feats.back();
            f.hasPredecessors = true;
            f.slug = line.substr(s, e - s);
            f.scope = stripUtf8(line.substr(sc, ap - sc));
            f.acceptance = stripUtf8(line.substr(ap + accept.size()));
            f.predecessors.clear();
            if (d != "none") {
                size_t a = 0;
                for (;;) {
                    size_t c = d.find(',', a);
                    f.predecessors.push_back(stripUtf8(d.substr(a, c == std::string::npos ? std::string::npos : c - a)));
                    if (c == std::string::npos) break;
                    a = c + 1;
                }
            }
        }
    }
    return feats;
}

// --- Round 6 amendments ----------------------------------------------------------------------------------------

std::vector<std::string> spanIds(const std::string& span) {
    // SPAN_RE = ^MG-(\d{3,})\.\.MG-(\d{3,})$  ($ also matches before a final newline)
    std::string s = span;
    if (!s.empty() && s.back() == '\n') s.pop_back();
    auto digits = [&](size_t& i) {
        size_t st = i;
        while (i < s.size() && isPyDigit(static_cast<unsigned char>(s[i]))) ++i;
        return s.substr(st, i - st);
    };
    if (!startsWith(s, "MG-")) return {};
    size_t i = 3;
    std::string a = digits(i);
    if (a.size() < 3 || s.compare(i, 5, "..MG-") != 0) return {};
    i += 5;
    std::string b = digits(i);
    if (b.size() < 3 || i != s.size()) return {};
    long long x = std::strtoll(a.c_str(), nullptr, 10), y = std::strtoll(b.c_str(), nullptr, 10);
    if (x > y || y - x > 1000000) return {};
    std::vector<std::string> out;
    for (long long n = x; n <= y; ++n) {
        std::string t = std::to_string(n);
        if (t.size() < 3) t = std::string(3 - t.size(), '0') + t;
        out.push_back("MG-" + t);
    }
    return out;
}

std::vector<Amendment> round6Amendments(const Paths& paths) {
    Value idMap;  // {} when unreadable
    idMap.kind = Value::Kind::Object;
    if (auto bytes = readFileBytes(paths.idMap)) {
        if (decodeUtf8Strict(*bytes)) {
            try {
                idMap = parse(*bytes);
            } catch (const ParseError&) {
                idMap = Value{};
                idMap.kind = Value::Kind::Object;
            }
        }
    }
    std::vector<Amendment> out;
    if (!idMap.isObject()) return out;
    const Value* am = idMap.find("amendments");
    if (!am || !pyTruthy(*am)) return out;
    for (const Value& h : pyIter(*am)) {
        if (!h.isObject()) continue;
        const Value* name = h.find("name");
        if (!name || !name->isString()) continue;
        const Value* first = h.find("first");
        const Value* last = h.find("last");
        std::string span = (first ? pyStr(*first) : "None") + ".." + (last ? pyStr(*last) : "None");
        auto ids = spanIds(span);
        if (ids.empty()) continue;
        out.push_back(Amendment{name->text, ids});
    }
    return out;
}

namespace {

std::vector<std::string> declaredAmendmentIds(const Value& d, const std::vector<Amendment>& amendments) {
    std::map<std::string, const Amendment*> known;
    for (const auto& a : amendments) known[a.name] = &a;
    std::vector<std::string> out;
    const Value* r = d.find("round6_amendments");
    if (!r || !pyTruthy(*r)) return out;
    for (const Value& x : pyIter(*r)) {
        if (!x.isObject()) continue;
        const Value* idsV = x.find("ids");
        std::vector<std::string> ids = spanIds(idsV && pyTruthy(*idsV) ? pyStr(*idsV) : std::string());
        if (ids.empty()) {
            const Value* name = x.find("name");
            if (name) {
                if (name->isArray() || name->isObject()) throw PythonError("TypeError: unhashable type");
                if (name->isString()) {
                    auto it = known.find(name->text);
                    if (it != known.end()) ids = it->second->ids;
                }
            }
        }
        std::vector<std::string> add;
        for (const auto& i : ids)
            if (std::find(out.begin(), out.end(), i) == out.end()) add.push_back(i);
        out.insert(out.end(), add.begin(), add.end());
    }
    return out;
}

}  // namespace

std::optional<long long> declaredTotal(const Value& d, const std::vector<Amendment>& amendments) {
    // round_blocks(d)
    std::vector<std::pair<long long, const Value*>> blocks;
    for (const auto& m : d.obj) {
        const std::string& k = m.key;
        if (k.size() <= 5 || k.compare(0, 5, "round") != 0) continue;
        bool digits = true;
        for (size_t i = 5; i < k.size(); ++i)
            if (!isPyDigit(static_cast<unsigned char>(k[i]))) digits = false;
        if (!digits || !m.value.isObject()) continue;
        const Value* bc = m.value.find("baseline_count");
        const Value* nc = m.value.find("new_count");
        if (!bc || !nc || !isIntLike(*bc) || !isIntLike(*nc)) continue;
        blocks.emplace_back(std::strtoll(k.c_str() + 5, nullptr, 10), &m.value);
    }
    if (blocks.empty()) return std::nullopt;
    std::stable_sort(blocks.begin(), blocks.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (size_t i = 1; i < blocks.size(); ++i)
        if (blocks[i].first == blocks[i - 1].first) throw PythonError("TypeError: '<' not supported between dicts");
    long long n = blocks.back().first;
    long long total = 0;
    bool firstB = true;
    for (const auto& [num, b] : blocks) {
        long long t = toLL(*b->find("baseline_count")) + toLL(*b->find("new_count"));
        if (firstB || t > total) total = t;
        firstB = false;
    }
    std::set<std::string> ids;
    if (const Value* feats = d.find("features")) {
        for (const Value& f : pyIter(*feats)) {
            if (!f.isObject()) continue;
            const Value* id = f.find("id");
            ids.insert(pyHashKey(id ? *id : Value{}));
        }
    }
    if (n == 4) {
        if (ids.count("SMG-611")) total += 1;
    } else if (n == 6) {
        std::vector<std::string> declared = declaredAmendmentIds(d, amendments);
        total += static_cast<long long>(declared.size());
        std::vector<std::string> all;  // ROUND6_AMENDMENTS keys (dict: unique, insertion order)
        for (const auto& a : amendments)
            for (const auto& i : a.ids)
                if (std::find(all.begin(), all.end(), i) == all.end()) all.push_back(i);
        for (const auto& a : all)
            if (ids.count("S" + a) && std::find(declared.begin(), declared.end(), a) == declared.end()) ++total;
    }
    return total;
}

}  // namespace mgledger
