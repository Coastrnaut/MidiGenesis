// Generated ledger pages (MG-839). See reports.h. Every helper mirrors the Python expression named beside it.
#include "reports.h"

#include "archive.h"
#include "ledger.h"
#include "mgid.h"
#include "pyfmt.h"
#include "text.h"

#include "midigenesis/core/platform.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <regex>
#include <system_error>
#include <vector>

namespace mgledger {

namespace fs = std::filesystem;

namespace {

const char* const kLinkPrefix = "../../../../";
const char* const kTestDirs[] = {"tests/unit", "tests/qt", "tests/gui", "tests/oracles", "tests/scripts", "tests/cmake"};
constexpr long long kRound2First = 137;

std::string joinU32(const std::vector<std::u32string>& parts, const std::u32string& sep) {
    std::u32string out;
    for (size_t i = 0; i < parts.size(); ++i) {
        if (i) out += sep;
        out += parts[i];
    }
    return u32ToWtf8(out);
}

std::u32string replaceAll(std::u32string s, const std::u32string& from, const std::u32string& to) {
    size_t pos = 0;
    while ((pos = s.find(from, pos)) != std::u32string::npos) {
        s.replace(pos, from.size(), to);
        pos += to.size();
    }
    return s;
}

std::string replaceAllUtf8(const std::string& s, const std::string& from, const std::string& to) {
    std::string out = s;
    size_t pos = 0;
    while ((pos = out.find(from, pos)) != std::string::npos) {
        out.replace(pos, from.size(), to);
        pos += to.size();
    }
    return out;
}

// cell(text): " ".join(str(text).replace("|", "\\|").split())
std::string cell(const std::string& text) {
    std::u32string u = replaceAll(wtf8ToU32(text), U"|", U"\\|");
    return joinU32(pySplitWs(u), U" ");
}

// Gate evidence under .autonomy/evidence/ is local only (owner 2026-12-05: not in git): the pages name it without a
// link, so they are the same in every checkout whatever it holds locally.
bool isLocalEvidence(const std::string& rel) {
    return rel.rfind(".autonomy/evidence/", 0) == 0;
}

bool exists(const fs::path& root, const std::string& rel) {
    std::error_code ec;
    return fs::exists(root / pathFromUtf8(rel), ec);
}

// link(path, label=None)
std::string link(const std::string& path, const std::string* label = nullptr) {
    const std::string& shown = (label && !label->empty()) ? *label : path;
    return "[" + cell(shown) + "](" + kLinkPrefix + path + ")";
}

bool endsWith(const std::string& s, const std::string& suf) {
    return s.size() >= suf.size() && s.compare(s.size() - suf.size(), suf.size(), suf) == 0;
}

bool startsWith(const std::string& s, const std::string& pre) {
    return s.rfind(pre, 0) == 0;
}

std::vector<std::string> splitAny(const std::string& s, const std::string& seps) {
    std::vector<std::string> out(1);
    for (char c : s) {
        if (seps.find(c) != std::string::npos) out.emplace_back();
        else out.back().push_back(c);
    }
    return out;
}

std::vector<std::string> splitChar(const std::string& s, char sep) {
    return splitAny(s, std::string(1, sep));
}

std::vector<std::string> testTokens(const Value& feature) {
    std::vector<std::string> seen;
    const Value* checks = pyGet(feature, "checks");
    if (!checks) return seen;
    for (const Value& check : pyIter(*checks)) {
        const Value* pattern = pyGet(check, "tests");
        if (!pattern || !pyTruthy(*pattern)) continue;
        for (const std::string& raw : splitAny(pyRequireStr(*pattern, "tests"), "|,")) {
            std::string tok = u32ToWtf8(pyStrip(wtf8ToU32(replaceAllUtf8(raw, "\\.", "."))));
            if (endsWith(tok, ".")) tok += "*";
            if (!tok.empty() && std::find(seen.begin(), seen.end(), tok) == seen.end()) seen.push_back(tok);
        }
    }
    return seen;
}

std::string pathSortKey(const fs::path& p) {
    if constexpr (mg::platform::kCaseInsensitiveFileNames) {
        // PureWindowsPath orders by str(path).lower()
        std::string s = pathToUtf8(fs::path(p).make_preferred());
        return u32ToWtf8(pyLower(wtf8ToU32(s)));
    } else {
        return pathToUtf8(p);
    }
}

// _script_tests(): CTest names whose command runs a script under tests/ (tests/CMakeLists.txt and tests/*/CMakeLists.txt)
std::map<std::string, std::string> scriptTests(const fs::path& root) {
    std::vector<fs::path> lists = {root / "tests" / "CMakeLists.txt"};
    std::vector<fs::path> sub;
    std::error_code ec;
    for (fs::directory_iterator it(root / "tests", ec), end; !ec && it != end; it.increment(ec)) {
        fs::path cand = it->path() / "CMakeLists.txt";
        std::error_code ec2;
        if (fs::exists(cand, ec2)) sub.push_back(cand);
    }
    std::sort(sub.begin(), sub.end(), [](const fs::path& a, const fs::path& b) { return pathSortKey(a) < pathSortKey(b); });
    lists.insert(lists.end(), sub.begin(), sub.end());
    std::string text;
    for (size_t i = 0; i < lists.size(); ++i) {
        auto t = readTextUtf8(lists[i]);
        if (!t) throw PythonError("FileNotFoundError: " + pathToUtf8(lists[i]));
        if (i) text += "\n";
        text += *t;
    }
    static const std::regex pat(
        R"re(add_test\(NAME\s+(\S+)[^\n]*?"\$\{CMAKE_CURRENT_SOURCE_DIR\}/([^"]+\.(?:py|cmake))")re");
    std::map<std::string, std::string> out;
    for (std::sregex_iterator it(text.begin(), text.end(), pat), end; it != end; ++it)
        out[(*it)[1].str()] = "tests/" + (*it)[2].str();
    return out;
}

struct EvidenceCtx {
    fs::path root;
    std::map<std::string, std::string> scriptTests;
};

std::optional<std::string> testSource(const EvidenceCtx& c, const std::string& token) {
    auto it = c.scriptTests.find(token);
    if (it != c.scriptTests.end()) return it->second;
    for (const char* p : {"cli.", "studio.", "governance.", "policy."})
        if (startsWith(token, p)) return std::string("tests/CMakeLists.txt");
    if (token == "package") {
        // MG-856: the package check is cmake/check_package.cmake.
        if (exists(c.root, "cmake/check_package.cmake")) return std::string("cmake/check_package.cmake");
        return std::nullopt;
    }
    for (const char* d : kTestDirs)
        for (const char* ext : {".cpp", ".py", ".cmake"}) {
            std::string cand = std::string(d) + "/" + token + ext;
            if (exists(c.root, cand)) return cand;
        }
    return std::nullopt;
}

std::string testsCell(const EvidenceCtx& c, const Value& feature) {
    std::vector<std::string> parts;
    for (const std::string& tok : testTokens(feature)) {
        auto src = testSource(c, tok);
        std::string name = "`" + tok + "`";
        if (src) {
            std::string base = splitChar(*src, '/').back();
            parts.push_back(name + " (" + link(*src, &base) + ")");
        } else {
            parts.push_back(name);
        }
    }
    const Value* checks = pyGet(feature, "checks");
    if (parts.empty() && checks && pyTruthy(*checks)) return "full CTest suite (see manifest)";
    if (parts.empty()) return "-";
    std::string out;
    for (size_t i = 0; i < parts.size(); ++i) out += (i ? "<br>" : "") + parts[i];
    return out;
}

std::string notesCell(const Value& feature, size_t limit = 220) {
    std::vector<std::u32string> strs;
    const Value* notes = pyGet(feature, "notes");
    if (notes && pyTruthy(*notes))
        for (const Value& n : pyIter(*notes)) strs.push_back(wtf8ToU32(pyStr(n)));
    std::string text = cell(joinU32(strs, U" "));
    const Value* div = pyGet(feature, "divergence");
    if (div && pyTruthy(*div)) text = u32ToWtf8(pyStrip(wtf8ToU32(text + " Divergence: " + cell(pyStr(*div)))));
    std::u32string u = wtf8ToU32(text);
    if (u.size() > limit) {
        std::u32string head = u.substr(0, limit - 3);
        size_t e = head.size();
        while (e > 0 && isPySpace(head[e - 1])) --e;  // rstrip()
        text = u32ToWtf8(head.substr(0, e)) + "...";
    }
    return text.empty() ? "-" : text;
}

std::string evidenceCell(const EvidenceCtx& c, const Value& feature) {
    std::vector<std::string> out;
    const Value* ev = pyGet(feature, "evidence");
    if (ev) {
        for (const Value& p : pyIter(*ev)) {
            if (!pyTruthy(p)) continue;
            std::string rel = replaceAllUtf8(pyRequireStr(p, "evidence"), "\\", "/");
            auto parts = splitChar(rel, '/');
            std::string label;
            if (endsWith(rel, "manifest.json")) {
                // "/".join(rel.split("/")[-3:-1])
                size_t n = parts.size();
                size_t from = n >= 3 ? n - 3 : 0;
                size_t to = n >= 1 ? n - 1 : 0;
                for (size_t i = from; i < to; ++i) label += (i > from ? "/" : "") + parts[i];
            } else {
                label = parts.back();
            }
            if (isLocalEvidence(rel)) {
                out.push_back("`" + cell(label) + "` (local)");  // independent of what this checkout holds
                continue;
            }
            out.push_back(exists(c.root, rel) ? link(rel, &label) : "`" + cell(rel) + "` (missing)");
        }
    }
    if (out.empty()) return "-";
    std::string s;
    for (size_t i = 0; i < out.size(); ++i) s += (i ? "<br>" : "") + out[i];
    return s;
}

const Value* rvOf(const Value& feature) {
    const Value* rv = pyGet(feature, "real_validation");
    return (rv && pyTruthy(*rv)) ? rv : nullptr;  // (f.get("real_validation") or {})
}

std::string rvState(const Value& feature) {
    const Value* rv = rvOf(feature);
    if (!rv) return "not_applicable";
    const Value* st = pyGet(*rv, "state");
    return st ? pyStr(*st) : std::string("not_applicable");
}

[[maybe_unused]] bool rvStateIs(const Value& feature, const char* want) {
    const Value* rv = rvOf(feature);
    if (!rv) return std::string(want) == "not_applicable";
    const Value* st = pyGet(*rv, "state");
    if (!st) return std::string(want) == "not_applicable";
    return st->isString() && st->text == want;
}

std::string realCell(const Value& feature) {
    const Value* rv = rvOf(feature);
    Value empty;
    empty.kind = Value::Kind::Object;
    const Value& r = rv ? *rv : empty;
    const Value* stv = pyGet(r, "state");
    if (!stv || (stv->isString() && stv->text == "not_applicable")) return "n/a";
    std::vector<std::string> bits = {"**" + pyStr(*stv) + "**"};
    const Value* scope = pyGet(r, "scope");
    if (scope && pyTruthy(*scope)) bits.push_back(cell(pyStr(*scope)));
    const Value* note = pyGet(r, "note");
    if (note && pyTruthy(*note)) bits.push_back(cell(pyStr(*note)));
    const Value* evs = pyGet(r, "evidence");
    if (evs && pyTruthy(*evs)) {
        for (const Value& e : pyIter(*evs)) {
            const Value* path = e.isObject() ? pyGet(e, "path") : &e;
            if (path && pyTruthy(*path)) {
                std::string label = "evidence";
                std::string rel = replaceAllUtf8(pyRequireStr(*path, "path"), "\\", "/");
                if (isLocalEvidence(rel))
                    bits.push_back("evidence `" + cell(splitChar(rel, '/').back()) + "` (local)");
                else
                    bits.push_back(link(rel, &label));
            }
        }
    }
    std::string out = bits[0];
    if (bits.size() > 1) out += ": " + bits[1];
    if (bits.size() > 2) {
        out += " - ";
        for (size_t i = 2; i < bits.size(); ++i) out += (i > 2 ? " " : "") + bits[i];
    }
    return out;
}

bool isStr(const Value& v, const char* s) {
    return v.isString() && v.text == s;
}

std::string stateCell(const Value& feature) {
    const Value& state = pyItem(feature, "state");
    const Value* blocker = pyGet(feature, "blocker");
    if ((isStr(state, "blocked") || isStr(state, "failed")) && blocker && pyTruthy(*blocker))
        return "**" + pyStr(state) + "**: " + cell(pyStr(*blocker));
    if (isStr(state, "pending")) return "pending";
    return pyStr(state);
}

long long intValue(const Value& v) {
    if (v.kind == Value::Kind::Bool) return v.b ? 1 : 0;
    if (v.kind != Value::Kind::Int) throw PythonError("TypeError: unsupported operand type(s)");
    return std::stoll(v.text);
}

bool isRoundKey(const std::string& k) {
    if (k.size() <= 5 || k.compare(0, 5, "round") != 0) return false;
    return std::all_of(k.begin() + 5, k.end(), [](char c) { return c >= '0' && c <= '9'; });
}

struct Bound {
    long long n, lo, hi;
};

// round_bounds(ledger)
std::vector<Bound> roundBounds(const Value& ledger) {
    std::vector<std::pair<long long, const Value*>> blocks;
    for (const auto& m : ledger.obj)
        if (isRoundKey(m.key) && m.value.isObject()) blocks.emplace_back(pyIntOfString(m.key.substr(5)), &m.value);
    std::stable_sort(blocks.begin(), blocks.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    std::vector<Bound> out;
    for (size_t k = 0; k < blocks.size(); ++k) {
        long long n = blocks[k].first;
        const Value& b = *blocks[k].second;
        long long base = intValue(pyItem(b, "baseline_count"));
        if (out.empty() && n > 1) out.push_back({1, 1, base});
        long long hi = k + 1 < blocks.size() ? intValue(pyItem(*blocks[k + 1].second, "baseline_count"))
                                             : base + intValue(pyItem(b, "new_count"));
        // Four-digit chore 2026-12-09: a block with "first_id" (Round 8 on, written by `extend`) starts at that id, not
        // after its baseline count (MG-994..MG-999 are skipped); older blocks have none and count as before.
        long long lo = base + 1;
        if (const Value* fi = b.find("first_id"); fi && fi->isString()) {
            if (const auto first = mgid::number(fi->text)) {
                lo = *first;
                hi = k + 1 < blocks.size() ? hi : *first + intValue(pyItem(b, "new_count")) - 1;
            }
        }
        out.push_back({n, lo, hi});
    }
    return out;
}

std::string pad3(long long v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%03lld", v);
    return buf;
}

// Counter over values, iterated as sorted(st.items())
struct Counter {
    std::map<std::string, std::pair<Value, long long>> m;
    void add(const Value& v) {
        auto& e = m[pyHashKey(v)];
        if (e.second == 0) e.first = v;
        ++e.second;
    }
    long long get(const char* key) const {
        auto it = m.find(pyHashKey(Value::str(key)));
        return it == m.end() ? 0 : it->second.second;
    }
    std::vector<std::pair<Value, long long>> sortedItems() const {
        std::vector<Value> keys;
        for (const auto& e : m) keys.push_back(e.second.first);
        std::vector<std::pair<Value, long long>> out;
        for (const Value& k : pySorted(keys)) out.emplace_back(k, m.at(pyHashKey(k)).second);
        return out;
    }
};

std::vector<std::string> roundsTable(const Value& ledger) {
    if (!ledger.find("round4")) return {};
    std::vector<std::string> lines = {"", "| Round | IDs | Records | Passed | States |", "|---|---|---:|---:|---|"};
    const Value& features = pyItem(ledger, "features");
    for (const Bound& b : roundBounds(ledger)) {
        Counter st;
        long long members = 0;
        for (const Value& f : pyIter(features)) {
            long long num = pyIntOfString(pySliceFrom(pyRequireStr(pyItem(f, "id"), "id"), 3));
            if (b.lo <= num && num <= b.hi) {
                ++members;
                st.add(pyItem(f, "state"));
            }
        }
        std::string states;
        bool first = true;
        for (const auto& [k, v] : st.sortedItems()) {
            states += (first ? "" : ", ") + pyStr(k) + " " + std::to_string(v);
            first = false;
        }
        lines.push_back("| " + std::to_string(b.n) + " | MG-" + pad3(b.lo) + "..MG-" + pad3(b.hi) + " | " +
                        std::to_string(members) + " | " + std::to_string(st.get("pass")) + " | " + states + " |");
    }
    // MG-1001 (lead QA item 2): Round 7 has no ledger round block; say where its ids are counted
    if (ledger.find("round6") && !ledger.find("round7")) {
        lines.push_back("");
        lines.push_back("Round 6 row: Round 7 ran as the Round 6 amendment round7pre1206 and has no ledger round block;"
                        " its ids are counted in this row.");
    }
    return lines;
}

// MG-1001 (R8F01-AC03): superseded and retired features keep their own state; the table shows both facts.
std::vector<std::string> accountingTable(const Value& features) {
    std::vector<std::string> rows;
    if (!features.isArray()) return {};
    std::map<std::string, const Value*> byId;
    for (const Value& f : features.arr)
        if (const Value* id = pyGet(f, "id"); id && id->isString()) byId[id->text] = &f;
    for (const Value& f : features.arr) {
        const Value* succ = pyGet(f, "successor");
        const Value* ret = pyGet(f, "retired");
        if (!succ && !ret) continue;
        std::string sc = "-", rc = "-";
        if (succ) {
            sc = pyStr(*succ);
            if (succ->isString())
                if (auto it = byId.find(succ->text); it != byId.end()) sc += " (" + pyStr(pyItem(*it->second, "state")) + ")";
        }
        if (ret) {
            rc = "retired: " + (ret->isString() ? ret->text : pyStr(*ret));
        }
        rows.push_back("| " + pyStr(pyItem(f, "id")) + " | " + pyStr(pyItem(f, "name")) + " | " +
                       pyStr(pyItem(f, "state")) + " (original) | " + sc + " | " + rc + " |");
    }
    if (rows.empty()) return rows;
    std::vector<std::string> out = {"", "| ID | Feature | Own state | Successor | Retirement |", "|---|---|---|---|---|"};
    out.insert(out.end(), rows.begin(), rows.end());
    return out;
}

std::string join(const std::vector<std::string>& lines, const char* sep) {
    std::string out;
    for (size_t i = 0; i < lines.size(); ++i) {
        if (i) out += sep;
        out += lines[i];
    }
    return out;
}

// re.search(r"not owner approval|lead session|autonomous|owner|blocked on", s, re.I): ASCII case folding plus the
// extra equivalences of Python's re module for these letters (i ~ U+0130/U+0131, k ~ U+212A, s ~ U+017F).
bool decisionMatch(const std::string& s) {
    std::u32string u = wtf8ToU32(s);
    for (char32_t& c : u) {
        if (c >= U'A' && c <= U'Z') c = c - U'A' + U'a';
        else if (c == 0x130 || c == 0x131) c = U'i';
        else if (c == 0x212A) c = U'k';
        else if (c == 0x17F) c = U's';
    }
    for (const char32_t* w : {U"lead session", U"autonomous", U"owner", U"blocked on"})
        if (u.find(w) != std::u32string::npos) return true;
    return false;
}

}  // namespace

size_t pySplitlinesCount(const std::string& utf8) {
    std::u32string u = wtf8ToU32(utf8);
    auto isBreak = [](char32_t c) {
        return c == U'\n' || c == U'\r' || c == 0x0B || c == 0x0C || c == 0x1C || c == 0x1D || c == 0x1E ||
               c == 0x85 || c == 0x2028 || c == 0x2029;
    };
    size_t count = 0, i = 0;
    while (i < u.size()) {
        while (i < u.size() && !isBreak(u[i])) ++i;
        ++count;
        if (i < u.size()) {
            if (u[i] == U'\r' && i + 1 < u.size() && u[i + 1] == U'\n') ++i;
            ++i;
        }
    }
    return count;
}

std::string nativeRel(const std::string& posixRel) {
    if constexpr (mg::platform::kWindows) return replaceAllUtf8(posixRel, "/", "\\");
    else return posixRel;
}

std::optional<std::string> readTextUtf8(const fs::path& p) {
    auto bytes = readFileBytes(p);
    if (!bytes) return std::nullopt;
    if (!decodeUtf8Strict(*bytes)) throw PythonError("UnicodeDecodeError: 'utf-8' codec can't decode " + pathToUtf8(p));
    return universalNewlines(*bytes);
}

bool pyWrite(const std::string& utf8) {
    auto enc = encodeStdout(wtf8ToU32(utf8));
    if (!enc) return false;
    std::fwrite(enc->data(), 1, enc->size(), stdout);
    return true;
}

std::string platformNewlines(const std::string& text) {
    if constexpr (mg::platform::kWindows) return replaceAllUtf8(text, "\n", "\r\n");
    else return text;
}

// owner decision 97: where an archived row's evidence is: its full row in the ledger at archived_from
static std::string archivedEvidenceCell(const Value& ledger) {
    auto src = archiveSource(ledger);
    if (!src) return "archived (no archived_from)";
    return "archived: full row in `" + src->commit.substr(0, 10) + ":" + cell(src->path) + "`";
}

std::string renderFeatureEvidence(const Value& ledger, const fs::path& root) {
    EvidenceCtx c{root, scriptTests(root)};
    const Value& features = pyItem(ledger, "features");
    std::vector<Value> feats = pyIter(features);
    Counter states, reals;
    for (const Value& f : feats) {
        states.add(pyItem(f, "state"));
        reals.add(Value::str(rvState(f)));
    }
    const Value* upd = pyGet(ledger, "updated_utc");
    const Value* cur = pyGet(ledger, "current");
    std::vector<std::string> lines = {
        "# Feature evidence",
        "",
        "Generated by `mg_ledger evidence` from [`.autonomy/ledger.json`](../../../../.autonomy/ledger.json);"
        " do not edit by hand. Regenerate after every ledger update (`--check` fails when this file is stale).",
        "",
        "Ledger updated " + (upd ? pyStr(*upd) : std::string("unknown")) + "; current feature " +
            (cur ? pyStr(*cur) : std::string("-")) + ".",
        "",
        "- **State** is the ledger gate state. `pass` means native Windows build and the listed CTest checks"
        " exited 0 with hashed logs (enforced by `mg_ledger validate`).",
        "- **Tests** are the CTest names or `-R` patterns the gate ran; run one with"
        " `ctest --preset windows-msvc-release -R <name>`.",
        "- **Ledger notes** are the gate's own notes (truncated); the full text is in the ledger.",
        "- **Evidence** names the gate run (feature/run id); its manifest and logs stay local in .autonomy/evidence/ (not in"
        " git), the ledger keeps each check's command, exit code and log SHA-256.",
        "- **Real validation** is a separate sub-gate for claims that need real hardware, real models, a DAW or"
        " a human. A feature can pass its automated gate while this stays pending or blocked; such claims are"
        " not made anywhere in the docs.",
        "",
        "| Summary | Count |",
        "|---|---|",
    };
    for (const char* key : {"pass", "pending", "blocked", "failed"})
        if (long long n = states.get(key)) lines.push_back(std::string("| features ") + key + " | " + std::to_string(n) + " |");
    for (const char* key : {"pass", "pending", "blocked"})
        if (long long n = reals.get(key))
            lines.push_back(std::string("| real-validation sub-gates ") + key + " | " + std::to_string(n) + " |");
    {
        long long superseded = 0, retired = 0;
        for (const Value& f : feats) {
            if (pyGet(f, "successor")) ++superseded;
            if (pyGet(f, "retired")) ++retired;
        }
        if (superseded) lines.push_back("| features superseded | " + std::to_string(superseded) + " |");
        if (retired) lines.push_back("| features retired | " + std::to_string(retired) + " |");
    }
    for (auto& l : roundsTable(ledger)) lines.push_back(l);
    for (auto& l : accountingTable(features)) lines.push_back(l);
    lines.push_back("");
    lines.push_back("| ID | Feature | State | Tests | Evidence | Real validation | Ledger notes |");
    lines.push_back("|---|---|---|---|---|---|---|");
    for (const Value& f : feats) {
        const Value* spec = pyGet(f, "spec_path");
        const Value& nameV = pyItem(f, "name");
        std::string name = cell(pyStr(nameV));
        if (spec && pyTruthy(*spec)) {
            const std::string& sp = pyRequireStr(*spec, "spec_path");
            if (exists(root, sp)) {
                std::string label = pyTruthy(nameV) ? pyStr(nameV) : std::string();
                name = link(sp, &label);
            }
        }
        // owner decision 97: an archived row's checks and evidence are in its full row at the ledger's archived_from
        const std::string ev = isArchivedRow(f) ? archivedEvidenceCell(ledger) : evidenceCell(c, f);
        lines.push_back("| " + pyStr(pyItem(f, "id")) + " | " + name + " | " + stateCell(f) + " | " + testsCell(c, f) +
                        " | " + ev + " | " + realCell(f) + " | " + notesCell(f) + " |");
    }
    return join(lines, "\n") + "\n";
}

std::string renderOwnerReview(const Value& d) {
    const Value& featsV = pyItem(d, "features");
    std::vector<Value> feats = pyIter(featsV);
    // newest_round(d): well-formed round<N> blocks (int baseline_count and new_count)
    long long newest = 0;
    bool any = false;
    for (const auto& m : d.obj) {
        if (!isRoundKey(m.key) || !m.value.isObject()) continue;
        const Value* bc = m.value.find("baseline_count");
        const Value* nc = m.value.find("new_count");
        auto isInt = [](const Value* v) { return v && (v->kind == Value::Kind::Int || v->kind == Value::Kind::Bool); };
        if (!isInt(bc) || !isInt(nc)) continue;
        long long n = pyIntOfString(m.key.substr(5));
        if (!any || n > newest) newest = n;
        any = true;
    }
    long long title = (any && newest != 0) ? std::max<long long>(3, newest) : 3;
    std::vector<std::string> L = {"# Cumulative owner review (Rounds 1\xE2\x80\x93" + std::to_string(title) + ")", "",
        "Generated from `.autonomy/ledger.json` by `mg_ledger owner-review --write` (MG-146).",
        "Do not edit by hand; CTest `governance.owner_review` fails when this file is stale.", "",
        "## Blocked features", "", "| Feature | Name | Blocker |", "|---|---|---|"};
    size_t blocked = 0;
    for (const Value& f : feats) {
        const Value& st = pyItem(f, "state");
        if (!(isStr(st, "blocked") || isStr(st, "failed"))) continue;
        ++blocked;
        const Value* b = pyGet(f, "blocker");
        std::string bl = (b && pyTruthy(*b)) ? pyStr(*b) : std::string();
        L.push_back("| " + pyStr(pyItem(f, "id")) + " | " + pyStr(pyItem(f, "name")) + " | " +
                    replaceAllUtf8(bl, "|", "/") + " |");
    }
    if (!blocked) L.push_back("| none | | |");
    L.insert(L.end(), {"", "## Real-validation sub-gates awaiting the owner", "",
                       "| Feature | Scope | State | Owner action / note |", "|---|---|---|---|"});
    size_t rows = 0;
    for (const Value& f : feats) {
        const Value* rv = pyGet(f, "real_validation");
        Value empty;
        empty.kind = Value::Kind::Object;
        const Value* st = pyGet(rv ? *rv : empty, "state");
        if (!st || !(isStr(*st, "pending") || isStr(*st, "blocked"))) continue;
        ++rows;
        const Value* scope = pyGet(*rv, "scope");
        const Value* note = pyGet(*rv, "note");
        std::string nt = (note && pyTruthy(*note)) ? pyStr(*note) : std::string("not started");
        L.push_back("| " + pyStr(pyItem(f, "id")) + " | " + (scope ? pyStr(*scope) : std::string()) + " | " +
                    pyStr(pyItem(*rv, "state")) + " | " + replaceAllUtf8(nt, "|", "/") + " |");
    }
    if (!rows) L.push_back("| none | | | |");
    L.insert(L.end(), {"", "## Autonomous decisions recorded in the ledger", "",
                       "Divergence notes and notes that record autonomous or lead-session decisions. The owner may revisit any of them.", ""});
    size_t n = 0;
    for (const Value& f : feats) {
        const std::string& id = pyRequireStr(pyItem(f, "id"), "id");
        if (pyIntOfString(pySliceFrom(id, 3)) < kRound2First) continue;
        std::vector<std::string> items;
        const Value* div = pyGet(f, "divergence");
        if (div && pyTruthy(*div)) items.push_back("divergence: " + pyStr(*div));
        const Value* notes = pyGet(f, "notes");
        if (notes) {
            for (const Value& x : pyIter(*notes)) {
                std::string s = pyStr(x);
                if (!decisionMatch(s)) continue;
                if (startsWith(s, "R6 id:") || startsWith(s, "R6 proposal ") || startsWith(s, "R6 amendment ")) continue;
                items.push_back("note: " + s);
            }
        }
        for (const auto& it : items) {
            L.push_back("- " + id + " (" + pyStr(pyItem(f, "name")) + "): " + it);
            ++n;
        }
    }
    if (!n) L.push_back("- none");
    L.push_back("");
    L.push_back("Totals: " + std::to_string(blocked) + " blocked feature(s), " + std::to_string(rows) +
                " real-validation sub-gate(s) awaiting the owner, " + std::to_string(n) + " recorded decision(s).");
    L.push_back("");
    return join(L, "\n");
}

}  // namespace mgledger
