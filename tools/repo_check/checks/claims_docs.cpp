// claims-docs (MG-866, port of tests/r6/claims_docs/check_claims_docs.py of MG-650): claims-code alignment
// checks of the README, the engines guide and the spec 215 amendment against main. Offline, read-only.
//   mg_repo_check claims-docs readme-status [--readme F --ledger F]   governance.r6_readme_status
//   mg_repo_check claims-docs loopback      [--readme F --policy F]   docs.r6_readme_loopback_wording
//   mg_repo_check claims-docs engines       [--guide F --generators D] docs.r6_engines_determinism_scope
//   mg_repo_check claims-docs spec215       [--spec F --amendment F --constants F] docs.r6_spec215_soft_tempo
//   mg_repo_check claims-docs evidence --out FILE   (runs the four checks, writes the evidence JSON; not a test)
// Without file overrides a mode runs the real check, then its planted negative self-test (temporary copies, each must be
// rejected with its error code; the cases run in-process). With an override it runs only the check on the given files.
// Exit codes: 0 pass, 1 check failure (`ERROR <code>: ...`), 2 usage error or unreadable input (`ERROR USAGE: ...`).
// The evidence mode reads the HEAD revision from the .git folder or file (worktrees) and its refs or packed-refs, since
// mg_repo_check starts no process; durations come from std::chrono::steady_clock.
#include <algorithm>
#include <iterator>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <iostream>
#include <map>
#include <regex>
#include <set>
#include <sstream>

#include "midigenesis/core/project.h"  // MG-1026: product SHA-256 (was the oracle copy)
#include "helpers/py_json.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr const char* kReadme = "README.md";
constexpr const char* kLedger = ".autonomy/ledger.json";
constexpr const char* kPolicy = "src/qt/local_detect.cpp";
constexpr const char* kGuide = "docs/guides/engines.md";
constexpr const char* kGenerators = "src/generators";
constexpr const char* kSpec215 = "specs/215-mg-215-genre-specialist/spec.md";
constexpr const char* kAmendment215 = "specs/215-mg-215-genre-specialist/amendments/001.md";
constexpr const char* kConstants = "include/midigenesis/generators/song.h";
constexpr const char* kFixtures = "tests/r6/claims_docs/fixtures";
constexpr const char* kCommit215 = "a7b6f391";
constexpr const char* kSpec215Original = "every tempo of the score's tempo map lies in [tempoMin, tempoMax]";

struct UsageError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

std::string readFile(const fs::path& p) {
    auto t = py::readText(p);
    if (!t) throw UsageError("cannot read " + utf8(p) + ": no such file or not readable");
    return *t;
}

void putFile(const fs::path& p, std::string_view text) {
    if (!py::writeText(p, text)) throw UsageError("cannot write " + utf8(p));
}

// re.sub(r"\s+", " ", text) with Python's Unicode whitespace.
std::string collapseWs(std::string_view text) {
    std::string out;
    bool ws = false;
    for (char32_t c : py::codepoints(text)) {
        if (py::isSpace(c)) {
            if (!ws) out += ' ';
            ws = true;
        } else {
            py::appendUtf8(out, c);
            ws = false;
        }
    }
    return out;
}

std::string norm(std::string_view text) { return asciiLower(py::strip(collapseWs(text))); }

// Text from the `## heading` line up to the next `## ` heading (nullopt when absent).
std::optional<std::string> section(const std::string& text, std::string_view heading) {
    const std::string want = "## " + std::string(heading);
    std::size_t start = 0;
    while (start <= text.size()) {
        std::size_t eol = text.find('\n', start);
        if (eol == std::string::npos) eol = text.size();
        std::string_view line(text.data() + start, eol - start);
        if (line.substr(0, want.size()) == want &&
            line.substr(want.size()).find_first_not_of(" \t") == std::string_view::npos) {
            const std::size_t end = eol;
            const std::size_t nxt = text.find("\n## ", end);
            return nxt == std::string::npos ? text.substr(end) : text.substr(end, nxt + 1 - end);
        }
        if (eol >= text.size()) break;
        start = eol + 1;
    }
    return std::nullopt;
}

std::string regexEscape(std::string_view s) {
    std::string out;
    for (char ch : s) {
        if (std::string_view("\\^$.|?*+()[]{}").find(ch) != std::string_view::npos) out += '\\';
        out += ch;
    }
    return out;
}

// Python \w on the code point starting at text[pos] (approximation for non-ASCII: letters count, punctuation and
// spaces in the general punctuation, Latin-1 symbol and CJK symbol blocks do not).
bool wordAt(const std::string& text, std::size_t pos) {
    if (pos >= text.size()) return false;
    const unsigned char ch = static_cast<unsigned char>(text[pos]);
    if (ch < 0x80) return std::isalnum(ch) || ch == '_';
    const auto cps = py::codepoints(std::string_view(text).substr(pos, 4));
    if (cps.empty()) return false;
    const char32_t c = cps[0];
    if (py::isSpace(c)) return false;
    if ((c >= 0xA0 && c <= 0xBF) || c == 0xD7 || c == 0xF7 || (c >= 0x2000 && c <= 0x2BFF) || (c >= 0x3000 && c <= 0x303F))
        return false;
    return true;
}

struct Result {
    std::vector<std::string> errs;
    std::vector<std::string> info;
    std::string summary;
};

// ------------------------------------------------------------------------------------------------ (1) README status

struct Expectation {
    int latest = 1;
    long long records = 0;
    std::map<int, long long> breakdown;
    long long backlog = -1;  // MG-3434: the consolidated backlog's record count, -1 without a backlog block
    std::vector<std::string> errs;
};

bool isRoundKey(const std::string& k) {
    if (k.size() <= 5 || k.compare(0, 5, "round") != 0) return false;
    for (std::size_t i = 5; i < k.size(); ++i)
        if (!std::isdigit(static_cast<unsigned char>(k[i]))) return false;
    return true;
}

Expectation ledgerExpectation(const py::Value& ledger) {
    Expectation e;
    std::vector<int> rounds;
    for (const auto& k : ledger.keys())
        if (isRoundKey(k)) rounds.push_back(std::stoi(k.substr(5)));
    if (!rounds.empty()) e.latest = *std::max_element(rounds.begin(), rounds.end());
    const py::Value features = ledger.get("features", py::Value::array());
    e.records = static_cast<long long>(features.size());
    // MG-3434 (one consolidated backlog): the backlog's records are counted apart from the last declared block
    long long declaredRecords = e.records;
    if (const py::Value* bl = ledger.find("backlog")) {
        const py::Value* c = bl->isObj() ? bl->find("count") : nullptr;
        if (!c || !c->isInt()) {
            e.errs.push_back("ERROR RS5: ledger backlog has no integer count; the breakdown cannot be derived");
            return e;
        }
        e.backlog = c->integer();
        declaredRecords -= e.backlog;
    }
    if (e.latest == 1) {
        e.breakdown[1] = declaredRecords;
        return e;
    }
    // Round 8 allocation 2026-12-09: a round with no ledger block (Round 7 ran as the Round 6 amendment round7pre1206)
    // counts with the round before it; a declared block without baseline_count is still RS5.
    std::sort(rounds.begin(), rounds.end());
    rounds.erase(std::unique(rounds.begin(), rounds.end()), rounds.end());
    std::map<int, long long> base;
    for (int k : rounds) {
        if (k < 2) continue;
        const py::Value* sec = ledger.find("round" + std::to_string(k));
        const py::Value* bc = sec && sec->isObj() ? sec->find("baseline_count") : nullptr;
        if (!bc || !bc->isInt()) {
            e.errs.push_back("ERROR RS5: ledger round" + std::to_string(k) +
                             " has no baseline_count; the per-round breakdown cannot be derived");
            e.breakdown.clear();
            return e;
        }
        base[k] = bc->integer();
    }
    if (base.empty() || base.begin()->first != 2) {
        e.errs.push_back("ERROR RS5: ledger round2 has no baseline_count; the per-round breakdown cannot be derived");
        e.breakdown.clear();
        return e;
    }
    e.breakdown[1] = base.begin()->second;
    for (auto it = base.begin(); it != base.end(); ++it) {
        auto next = std::next(it);
        e.breakdown[it->first] = (next == base.end() ? declaredRecords : next->second) - it->second;
    }
    return e;
}

py::Value loadLedger(const fs::path& p) {
    std::string err;
    auto v = py::loads(readFile(p), &err);
    if (!v) throw UsageError(utf8(p) + " is not JSON: " + err);
    return *v;
}

Result checkReadmeStatus(const fs::path& readme, const fs::path& ledgerPath) {
    const std::string text = readFile(readme);
    const py::Value ledger = loadLedger(ledgerPath);
    Expectation e = ledgerExpectation(ledger);
    Result r;
    r.errs = e.errs;
    const auto status = section(text, "Status");
    if (!status) {
        r.errs.push_back("ERROR RS3: README has no '## Status' section");
        return r;
    }
    std::smatch mRound, mRec;
    static const std::regex rxRound(R"(<!--\s*status:round\s*-->\s*Round\s+(\d+))");
    static const std::regex rxRec(R"(<!--\s*status:records\s*-->\s*(\d+))");
    const bool hasRound = std::regex_search(*status, mRound, rxRound);
    const bool hasRec = std::regex_search(*status, mRec, rxRec);
    if (!hasRound) {
        r.errs.push_back("ERROR RS3: Status section has no '<!--status:round-->Round N' marker");
    } else {
        const long long found = std::stoll(mRound[1].str());
        r.info.push_back("round expected " + std::to_string(e.latest) + " found " + std::to_string(found));
        if (found != e.latest)
            r.errs.push_back("ERROR RS1: README status names Round " + std::to_string(found) +
                             ", the ledger's latest declared round is Round " + std::to_string(e.latest));
    }
    if (!hasRec) {
        r.errs.push_back("ERROR RS3: Status section has no '<!--status:records-->N' marker");
    } else {
        const long long found = std::stoll(mRec[1].str());
        r.info.push_back("records expected " + std::to_string(e.records) + " found " + std::to_string(found));
        if (found != e.records)
            r.errs.push_back("ERROR RS2: README status states " + std::to_string(found) + " records, the ledger holds " +
                             std::to_string(e.records));
    }
    const std::string flat = collapseWs(*status);
    for (const auto& [k, n] : e.breakdown) {
        // (?<![0-9]){n} Round {k}\b
        const std::string needle = std::to_string(n) + " Round " + std::to_string(k);
        bool ok = false;
        for (std::size_t pos = flat.find(needle); pos != std::string::npos; pos = flat.find(needle, pos + 1)) {
            const bool before = pos > 0 && std::isdigit(static_cast<unsigned char>(flat[pos - 1]));
            if (!before && !wordAt(flat, pos + needle.size())) {
                ok = true;
                break;
            }
        }
        if (!ok)
            r.errs.push_back("ERROR RS5: Status section does not state '" + std::to_string(n) + " Round " +
                             std::to_string(k) + "' (ledger breakdown)");
    }
    if (e.backlog >= 0) {  // MG-3434: "<count> backlog"
        const std::string needle = std::to_string(e.backlog) + " backlog";
        bool ok = false;
        for (std::size_t pos = flat.find(needle); pos != std::string::npos; pos = flat.find(needle, pos + 1))
            if (!(pos > 0 && std::isdigit(static_cast<unsigned char>(flat[pos - 1]))) && !wordAt(flat, pos + needle.size())) {
                ok = true;
                break;
            }
        if (!ok)
            r.errs.push_back("ERROR RS5: Status section does not state '" + needle + "' (ledger backlog count)");
    }
    static const std::regex rxStale(R"(Still being implemented\s*\|[^\n]*Round 4)");
    if (std::regex_search(text, rxStale))
        r.errs.push_back("ERROR RS6: the not-done table still lists the Round 4 features as being implemented");
    r.summary = "round " + std::to_string(e.latest) + " records " + std::to_string(e.records);
    return r;
}

// ------------------------------------------------------------------------------------------------ (2) loopback

constexpr const char* kStaleNetwork = "networking is off until you choose a mode";
constexpr const char* kNoOutbound = "no outbound connection";
struct Trigger {
    const char* name;
    const char* claimed;
    const char* phrase;
};
constexpr Trigger kTriggers[] = {
    {"AiAccepted", "after_acceptance", "after you accept AI generation"},
    {"AiSettingsOpened", "always", "opening AI settings checks only this computer"},
    {"PlainLaunch", "never", "a plain launch contacts nothing"},
};

const Trigger* findTrigger(const std::string& name) {
    for (const auto& t : kTriggers)
        if (name == t.name) return &t;
    return nullptr;
}

std::optional<std::string> functionBody(const std::string& src, const std::regex& signature) {
    std::smatch m;
    if (!std::regex_search(src, m, signature)) return std::nullopt;
    const std::size_t afterSig = static_cast<std::size_t>(m.position(0) + m.length(0));
    const std::size_t start = src.find('{', afterSig);
    if (start == std::string::npos) return std::nullopt;
    int depth = 0;
    for (std::size_t i = start; i < src.size(); ++i) {
        if (src[i] == '{') ++depth;
        else if (src[i] == '}') {
            if (--depth == 0) return src.substr(start + 1, i - start - 1);
        }
    }
    return std::nullopt;
}

std::string classify(const std::string& expr) {
    const std::string e = py::strip(expr);
    if (e == "false") return "never";
    if (e == "true") return "always";
    return "after_acceptance";
}

Result checkLoopback(const fs::path& readme, const fs::path& policy) {
    const std::string text = norm(readFile(readme));
    const std::string src = readFile(policy);
    Result r;
    static const std::regex sigAllowed(R"(bool\s+probeAllowed\s*\()");
    static const std::regex sigNames(R"(QString\s+probeTriggerName\s*\()");
    const auto body = functionBody(src, sigAllowed);
    const auto namesBody = functionBody(src, sigNames);
    if (!body || !namesBody) {
        r.errs.push_back(
            "ERROR LW4: probeAllowed or probeTriggerName not found in the policy source; triggers cannot be classified");
        return r;
    }
    std::map<std::string, std::string> classes;
    static const std::regex rxCase(R"(case\s+ProbeTrigger::(\w+)\s*:\s*return\s+([^;]+);)");
    for (std::sregex_iterator it(body->begin(), body->end(), rxCase), end; it != end; ++it) {
        classes[(*it)[1].str()] = classify((*it)[2].str());
    }
    std::set<std::string> enumNames;
    static const std::regex rxName(R"(ProbeTrigger::(\w+))");
    for (std::sregex_iterator it(namesBody->begin(), namesBody->end(), rxName), end; it != end; ++it)
        enumNames.insert((*it)[1].str());
    for (const auto& name : enumNames)
        if (!classes.count(name))
            r.errs.push_back("ERROR LW4: trigger " + name + " has no classifiable 'case ...: return ...;' in probeAllowed");
    if (text.find(kStaleNetwork) != std::string::npos)
        r.errs.push_back(std::string("ERROR LW1: README still says '") + kStaleNetwork + "'");
    if (text.find(kNoOutbound) == std::string::npos)
        r.errs.push_back(std::string("ERROR LW2: README does not state '") + kNoOutbound + "'");
    std::set<std::string> all(enumNames);
    for (const auto& [k, v] : classes) all.insert(k);
    for (const auto& name : all) {
        const Trigger* t = findTrigger(name);
        const auto cls = classes.find(name);
        if (!t) {
            r.errs.push_back("ERROR LW4: trigger " + name + " (" + (cls != classes.end() ? cls->second : "unclassified") +
                             ") is not stated in the README");
            continue;
        }
        if (cls != classes.end()) {
            r.info.push_back("trigger " + name + " " + cls->second + " \"" + t->phrase + "\"");
            if (cls->second != t->claimed)
                r.errs.push_back("ERROR LW3: README claims " + name + " is '" + t->claimed + "' ('" + t->phrase +
                                 "') but probeAllowed makes it '" + cls->second + "'");
        }
        if (text.find(norm(t->phrase)) == std::string::npos)
            r.errs.push_back("ERROR LW5: README lacks the phrase '" + std::string(t->phrase) + "' for trigger " + name);
    }
    for (const auto& t : kTriggers)
        if (!classes.count(t.name) && !enumNames.count(t.name))
            r.errs.push_back("ERROR LW4: README states trigger " + std::string(t.name) +
                             ", which the policy source no longer has");
    r.summary = std::to_string(classes.size()) + " triggers";
    return r;
}

// ------------------------------------------------------------------------------------------------ (3) engines guide

constexpr const char* kDeterminismHeading = "Determinism, seeds and reproduction";

std::vector<std::string> bullets(const std::string& sec) {
    std::vector<std::string> out;
    for (const auto& line : splitLines(sec)) {
        if (line.rfind("- ", 0) == 0) out.push_back(py::strip(line.substr(2)));
        else if (!out.empty() && line.rfind("  ", 0) == 0 && !py::strip(line).empty()) out.back() += " " + py::strip(line);
    }
    return out;
}

std::string joinComma(const std::vector<std::string>& v) {
    std::string s;
    for (std::size_t i = 0; i < v.size(); ++i) s += (i ? ", " : "") + v[i];
    return s;
}

Result checkEngines(const fs::path& guide, const fs::path& generators) {
    std::error_code ec;
    if (!fs::is_directory(generators, ec)) throw UsageError("generator folder " + utf8(generators) + " not found");
    static const std::regex rxLibm(
        R"(std::(sin|cos|tan|asin|acos|atan2?|exp2?|expm1|pow|log|log2|log10|log1p|sqrt|cbrt|hypot)\s*\()");
    std::vector<std::string> libm;
    // MG-1030: recursive, so the engines in src/generators/engines and textures stay covered.
    for (const auto& entry : fs::recursive_directory_iterator(generators, ec)) {
        if (entry.path().extension() != ".cpp") continue;
        if (std::regex_search(readFile(entry.path()), rxLibm)) libm.push_back(utf8(entry.path().filename()));
    }
    std::sort(libm.begin(), libm.end());
    Result r;
    r.info.push_back("libm files " + std::to_string(libm.size()) + ": " + joinComma(libm));
    r.summary = std::to_string(libm.size()) + " libm files";
    const auto sec = section(readFile(guide), kDeterminismHeading);
    if (!sec) {
        r.errs.push_back(std::string("ERROR ED2: guide has no '## ") + kDeterminismHeading + "' section");
        return r;
    }
    if (!libm.empty()) {
        const auto items = bullets(*sec);
        for (const auto& b : items) {
            const std::string low = asciiLower(b);
            if (low.find("platform-independent") != std::string::npos && low.find("same build") == std::string::npos)
                r.errs.push_back("ERROR ED1: a determinism bullet says 'platform-independent' without the same-build scope");
        }
        std::vector<std::string> byte;
        for (const auto& b : items)
            if (asciiLower(b).find("byte-identical") != std::string::npos) byte.push_back(b);
        if (byte.empty())
            r.errs.push_back("ERROR ED2: no determinism bullet states the byte-identical claim with its same-build scope");
        for (const auto& b : byte) {
            const std::string low = asciiLower(b);
            std::vector<std::string> missing;
            for (const char* w : {"same build", "compiler", "flags"})
                if (low.find(w) == std::string::npos) missing.push_back(w);
            if (!missing.empty())
                r.errs.push_back("ERROR ED2: the byte-identical bullet is not scoped to the same build (missing: " +
                                 joinComma(missing) + ")");
        }
        const std::string flat = collapseWs(*sec);
        if (flat.find("E01") == std::string::npos)
            r.errs.push_back("ERROR ED3: the determinism section does not point to the E01 determinism census");
        if (flat.find("mismatch item 16") == std::string::npos)
            r.errs.push_back("ERROR ED3: the determinism section does not point to mismatch item 16");
    }
    return r;
}

// ------------------------------------------------------------------------------------------------ (4) spec 215

double constantOf(const std::string& src, const std::string& name) {
    const std::regex rx(regexEscape(name) + R"(\s*=\s*([0-9]*\.?[0-9]+))");
    std::smatch m;
    if (!std::regex_search(src, m, rx)) throw UsageError("constant " + name + " not found in the constants header");
    return *py::parseFloat(m[1].str());
}

std::string fmtG(double v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%g", v);
    return buf;
}

Result checkSpec215(const fs::path& spec, const fs::path& amendment, const fs::path& constants) {
    Result r;
    const std::string consts = readFile(constants);
    const double full = constantOf(consts, "kSoftRangeFullDeviation");
    const double warn = constantOf(consts, "kSoftRangeWarnDeviation");
    if (readFile(spec).find(kSpec215Original) == std::string::npos)
        r.errs.push_back(
            "ERROR SA5: spec.md no longer carries the original tempo definition (the historical text must stay readable)");
    std::error_code ec;
    if (!fs::is_regular_file(amendment, ec)) {
        r.errs.push_back("ERROR SA1: amendment " + utf8(amendment.filename()) + " not found");
        return r;
    }
    const std::string text = readFile(amendment);
    if (text.find(kCommit215) == std::string::npos)
        r.errs.push_back(std::string("ERROR SA2: amendment does not name commit ") + kCommit215);
    if (asciiLower(text).find("soft") == std::string::npos) r.errs.push_back("ERROR SA6: amendment does not state the soft ranges");
    const struct {
        const char* code;
        const char* label;
        double value;
    } items[] = {{"SA3", "Full-penalty deviation", full}, {"SA4", "Warning band", warn}};
    for (const auto& it : items) {
        const std::regex rx(regexEscape(it.label) + R"(:\s*\**\s*([0-9]*\.?[0-9]+)\s*%)");
        std::smatch m;
        if (!std::regex_search(text, m, rx)) {
            r.errs.push_back("ERROR " + std::string(it.code) + ": amendment has no '" + it.label + ": N%' statement");
        } else if (std::abs(*py::parseFloat(m[1].str()) / 100.0 - it.value) > 1e-9) {
            r.errs.push_back("ERROR " + std::string(it.code) + ": amendment states " + it.label + " " + m[1].str() +
                             "%, the code constant is " + fmtG(it.value * 100) + "%");
        }
    }
    r.info.push_back("constants full " + py::floatRepr(full) + " warn " + py::floatRepr(warn));
    r.summary = std::string("commit ") + kCommit215 + " full " + py::fixed(full, 2) + " warn " + py::fixed(warn, 2);
    return r;
}

// ------------------------------------------------------------------------------------------------ dispatch

using Overrides = std::map<std::string, std::string>;

const std::map<std::string, std::vector<std::string>>& modeOptions() {
    static const std::map<std::string, std::vector<std::string>> m = {
        {"readme-status", {"readme", "ledger"}},
        {"loopback", {"readme", "policy"}},
        {"engines", {"guide", "generators"}},
        {"spec215", {"spec", "amendment", "constants"}},
    };
    return m;
}

std::string testName(const std::string& sub) {
    if (sub == "readme-status") return "r6_readme_status";
    if (sub == "loopback") return "r6_readme_loopback_wording";
    if (sub == "engines") return "r6_engines_determinism_scope";
    return "r6_spec215_soft_tempo";
}

std::string ctestName(const std::string& sub) {
    return (sub == "readme-status" ? "governance." : "docs.") + testName(sub);
}

Result evaluate(const std::string& sub, const fs::path& root, const Overrides& ov) {
    auto p = [&](const char* key, const char* def) {
        const auto it = ov.find(key);
        return it != ov.end() ? pathFromUtf8(it->second) : root / pathFromUtf8(def);
    };
    if (sub == "readme-status") return checkReadmeStatus(p("readme", kReadme), p("ledger", kLedger));
    if (sub == "loopback") return checkLoopback(p("readme", kReadme), p("policy", kPolicy));
    if (sub == "engines") return checkEngines(p("guide", kGuide), p("generators", kGenerators));
    return checkSpec215(p("spec", kSpec215), p("amendment", kAmendment215), p("constants", kConstants));
}

// One planted case: description, expected code, override arguments.
struct Planted {
    std::string desc;
    std::string code;
    Overrides ov;
};

std::string replaceOnce(const std::string& text, const std::string& old, const std::string& neu) {
    const auto pos = text.find(old);
    if (pos == std::string::npos) throw UsageError("self-test anchor not found: " + py::reprString(old));
    return text.substr(0, pos) + neu + text.substr(pos + old.size());
}

// re.sub(rx, group(1) + repl, text, count=1)
std::string subFirstKeepGroup(const std::string& text, const std::regex& rx, const std::string& repl) {
    std::smatch m;
    if (!std::regex_search(text, m, rx)) return text;
    return m.prefix().str() + m[1].str() + repl + m.suffix().str();
}

std::vector<Planted> plantedReadmeStatus(const fs::path& root, const fs::path& tmp) {
    const std::string readme = readFile(root / kReadme);
    const py::Value ledger = loadLedger(root / kLedger);
    const Expectation e = ledgerExpectation(ledger);
    const std::string realLedger = utf8(root / pathFromUtf8(kLedger));
    std::vector<Planted> cases;
    auto put = [&](const std::string& name, const std::string& text) {
        putFile(tmp / name, text);
        return utf8(tmp / name);
    };
    std::string r = subFirstKeepGroup(readme, std::regex(R"((<!--\s*status:round\s*-->\s*Round\s+)\d+)"), "4");
    cases.push_back({"RS1 stale round 'Round 4'", "RS1", {{"readme", put("rs1.md", r)}, {"ledger", realLedger}}});
    r = subFirstKeepGroup(readme, std::regex(R"((<!--\s*status:records\s*-->\s*)\d+)"), "610");
    cases.push_back({"RS2 stale count 610", "RS2", {{"readme", put("rs2.md", r)}, {"ledger", realLedger}}});
    r = std::regex_replace(readme, std::regex(R"(<!--\s*status:(round|records)\s*-->)"), "");
    cases.push_back({"RS3 markers removed", "RS3", {{"readme", put("rs3.md", r)}, {"ledger", realLedger}}});
    {
        py::Value led = ledger;
        py::Value round = py::Value::object();
        round.set("baseline_count", py::Value::integer(e.records));
        round.set("new_count", py::Value::integer(1));
        led.set("round" + std::to_string(e.latest + 1), round);
        auto& feats = led["features"].items();
        py::Value extra = feats.back();
        extra.set("id", py::Value::string("MG-9999"));
        feats.push_back(extra);
        cases.push_back({"RS4 ledger with a new round and one more record", "RS1",
                         {{"readme", utf8(root / kReadme)}, {"ledger", put("rs4-ledger.json", py::dumps(led))}}});
    }
    const auto n = e.breakdown.find(e.latest);
    r = (n != e.breakdown.end() && n->second != 0)
            ? replaceOnce(readme, std::to_string(n->second) + " Round " + std::to_string(e.latest),
                          std::to_string(n->second - 1) + " Round " + std::to_string(e.latest))
            : readme;
    cases.push_back({"RS5 breakdown count wrong", "RS5", {{"readme", put("rs5.md", r)}, {"ledger", realLedger}}});
    if (e.backlog > 0) {  // MG-3434: the backlog count is stated on its own
        r = replaceOnce(readme, std::to_string(e.backlog) + " backlog", std::to_string(e.backlog - 1) + " backlog");
        cases.push_back({"RS5 backlog count wrong", "RS5", {{"readme", put("rs5b.md", r)}, {"ledger", realLedger}}});
    }
    r = readme + "\n| Still being implemented | The Round 4 features (MG-582..MG-610) |\n";
    cases.push_back({"RS6 stale not-done row", "RS6", {{"readme", put("rs6.md", r)}, {"ledger", realLedger}}});
    {
        py::Value led = ledger;
        const std::vector<std::string> keys = led.keys();
        for (const auto& k : keys)
            if (isRoundKey(k)) led.erase(k);
        cases.push_back({"RS7 ledger without round keys (Round 1 expected)", "RS1",
                         {{"readme", utf8(root / kReadme)}, {"ledger", put("rs7-ledger.json", py::dumps(led))}}});
    }
    const fs::path fx = root / pathFromUtf8(kFixtures);
    cases.push_back({"fixture readme_status_round4_unmarked.txt", "RS3",
                     {{"readme", utf8(fx / "readme_status_round4_unmarked.txt")}, {"ledger", realLedger}}});
    cases.push_back({"fixture readme_status_stale_count.txt", "RS2",
                     {{"readme", utf8(fx / "readme_status_stale_count.txt")}, {"ledger", realLedger}}});
    return cases;
}

std::vector<Planted> plantedLoopback(const fs::path& root, const fs::path& tmp) {
    const std::string readme = readFile(root / kReadme);
    const std::string policy = readFile(root / kPolicy);
    const std::string realR = utf8(root / kReadme), realP = utf8(root / pathFromUtf8(kPolicy));
    auto put = [&](const std::string& name, const std::string& text) {
        putFile(tmp / name, text);
        return utf8(tmp / name);
    };
    // Phrases may wrap across lines in the README: allow any whitespace between words.
    auto drop = [&](const std::string& text, const std::string& phrase) {
        std::string rx;
        for (const auto& w : py::split(phrase)) rx += (rx.empty() ? "" : R"(\s+)") + regexEscape(w);
        std::smatch m;
        if (!std::regex_search(text, m, std::regex(rx, std::regex::ECMAScript | std::regex::icase)))
            throw UsageError("self-test anchor not found: " + py::reprString(phrase));
        return m.prefix().str() + "XXXX" + m.suffix().str();
    };
    std::vector<Planted> cases;
    cases.push_back({"LW1 stale sentence restored", "LW1",
                     {{"readme", put("lw1.md", readme + "\nNetworking is off until you choose a mode in the Models panel.\n")},
                      {"policy", realP}}});
    cases.push_back({"LW2 no-outbound statement removed", "LW2",
                     {{"readme", put("lw2.md", drop(readme, kNoOutbound))}, {"policy", realP}}});
    cases.push_back({"LW3 plain launch allowed to probe", "LW3",
                     {{"readme", realR},
                      {"policy", put("lw3.cpp", subFirstKeepGroup(policy,
                                                                  std::regex(R"((case\s+ProbeTrigger::PlainLaunch\s*:\s*return\s+)false)"),
                                                                  "true"))}}});
    const std::string lw4 = replaceOnce(
        replaceOnce(policy, "case ProbeTrigger::PlainLaunch: return false;",
                    "case ProbeTrigger::PlainLaunch: return false;\n        case ProbeTrigger::AutoStart: return true;"),
        "case ProbeTrigger::PlainLaunch: return QStringLiteral(\"plain_launch\");",
        "case ProbeTrigger::PlainLaunch: return QStringLiteral(\"plain_launch\");\n"
        "        case ProbeTrigger::AutoStart: return QStringLiteral(\"auto_start\");");
    cases.push_back({"LW4 new trigger AutoStart", "LW4", {{"readme", realR}, {"policy", put("lw4.cpp", lw4)}}});
    cases.push_back({"LW5 AI-settings phrase removed", "LW5",
                     {{"readme", put("lw5.md", drop(readme, findTrigger("AiSettingsOpened")->phrase))}, {"policy", realP}}});
    return cases;
}

std::vector<Planted> plantedEngines(const fs::path& root, const fs::path& tmp) {
    const std::string guide = readFile(root / pathFromUtf8(kGuide));
    // MG-3786 removed the last direct libm call from the generators, so the real folder no longer arms the ED rules. The
    // planted cases use a copy of the rule's precondition instead: a generator folder with one direct std::exp call.
    const fs::path libmGens = tmp / "ed_generators";
    std::error_code dirEc;
    fs::create_directories(libmGens, dirEc);
    putFile(libmGens / "libm_call.cpp", "double f(double x) { return std::exp(x); }\n");
    const std::string gens = utf8(libmGens);
    const std::string head = std::string("## ") + kDeterminismHeading + "\n\n";
    auto put = [&](const std::string& name, const std::string& text) {
        putFile(tmp / name, text);
        return utf8(tmp / name);
    };
    std::vector<Planted> cases;
    cases.push_back({"ED1 original platform-independent bullet", "ED1",
                     {{"guide", put("ed1.md", replaceOnce(guide, head,
                                                          head + "- All randomness comes from platform-independent xoshiro256** streams.\n"))},
                      {"generators", gens}}});
    cases.push_back({"ED2 unscoped byte-identical bullet", "ED2",
                     {{"guide", put("ed2.md", replaceOnce(guide, head,
                                                          head + "- The same request and `--seed` produce byte-identical MIDI.\n"))},
                      {"generators", gens}}});
    cases.push_back({"ED3 E01 pointer removed", "ED3",
                     {{"guide", put("ed3a.md", py::replaceAll(guide, "E01", "E-x"))}, {"generators", gens}}});
    cases.push_back({"ED3 mismatch item 16 pointer removed", "ED3",
                     {{"guide", put("ed3b.md", std::regex_replace(guide, std::regex(R"(mismatch\s+item\s+16)"), "mismatch list"))},
                      {"generators", gens}}});
    return cases;
}

std::vector<Planted> plantedSpec215(const fs::path& root, const fs::path& tmp) {
    const std::string spec = utf8(root / pathFromUtf8(kSpec215));
    const fs::path amend = root / pathFromUtf8(kAmendment215);
    const std::string consts = utf8(root / pathFromUtf8(kConstants));
    const std::string text = readFile(amend);
    auto put = [&](const std::string& name, const std::string& t) {
        putFile(tmp / name, t);
        return utf8(tmp / name);
    };
    auto bump = [&](const std::string& label, const std::string& neu) {
        std::smatch m;
        if (!std::regex_search(text, m, std::regex("(" + regexEscape(label) + R"(:\s*\**\s*)[0-9]*\.?[0-9]+(\s*%))")))
            throw UsageError("self-test anchor not found: " + label);
        return m.prefix().str() + m[1].str() + neu + m[2].str() + m.suffix().str();
    };
    std::vector<Planted> cases;
    cases.push_back({"SA2 commit removed", "SA2",
                     {{"amendment", put("sa2.md", py::replaceAll(text, kCommit215, "0000000"))}, {"spec", spec}, {"constants", consts}}});
    cases.push_back({"SA3 full-penalty 25% -> 30%", "SA3",
                     {{"amendment", put("sa3.md", bump("Full-penalty deviation", "30"))}, {"spec", spec}, {"constants", consts}}});
    cases.push_back({"SA4 warning band 10% -> 15%", "SA4",
                     {{"amendment", put("sa4.md", bump("Warning band", "15"))}, {"spec", spec}, {"constants", consts}}});
    cases.push_back({"SA5 original spec line rewritten", "SA5",
                     {{"amendment", utf8(amend)},
                      {"spec", put("sa5-spec.md", replaceOnce(readFile(root / pathFromUtf8(kSpec215)), kSpec215Original,
                                                              "the tempo is near the profile range"))},
                      {"constants", consts}}});
    cases.push_back({"SA1 amendment deleted", "SA1",
                     {{"amendment", utf8(tmp / "missing-001.md")}, {"spec", spec}, {"constants", consts}}});
    return cases;
}

std::vector<Planted> planted(const std::string& sub, const fs::path& root, const fs::path& tmp) {
    if (sub == "readme-status") return plantedReadmeStatus(root, tmp);
    if (sub == "loopback") return plantedLoopback(root, tmp);
    if (sub == "engines") return plantedEngines(root, tmp);
    return plantedSpec215(root, tmp);
}

// Exit code and printed lines of one check run with overrides (no self-test), as the former child process.
struct Child {
    int exit = 0;
    std::vector<std::string> lines;
};

Child runOverridden(const std::string& sub, const fs::path& root, const Overrides& ov) {
    Child c;
    try {
        Result r = evaluate(sub, root, ov);
        c.lines = r.info;
        c.lines.insert(c.lines.end(), r.errs.begin(), r.errs.end());
        if (!r.errs.empty()) {
            c.lines.push_back(testName(sub) + ": FAILED (" + std::to_string(r.errs.size()) + " errors)");
            c.exit = kExitDefects;
        } else {
            c.lines.push_back(testName(sub) + ": OK " + r.summary);
        }
    } catch (const UsageError& e) {
        c.lines.push_back(std::string("ERROR USAGE: ") + e.what());
        c.exit = kExitError;
    }
    return c;
}

bool rejectedWith(const Child& c, const std::string& code) {
    if (c.exit != kExitDefects) return false;
    const std::string needle = "ERROR " + code + ":";
    for (const auto& l : c.lines)
        if (l.find(needle) != std::string::npos) return true;
    return false;
}

std::string tail(const std::vector<std::string>& lines, std::size_t n) {
    std::string s;
    for (std::size_t i = 0; i < lines.size(); ++i) s += (i ? "\n" : "") + lines[i];
    s = py::strip(s);
    return s.size() > n ? s.substr(s.size() - n) : s;
}

struct SelfTestResult {
    int rejected = 0;
    int total = 0;
    std::vector<std::string> errs;
};

SelfTestResult selfTestMode(const std::string& sub, const fs::path& root) {
    TempTree tmp("mg650");
    const auto cases = planted(sub, root, tmp.root());
    SelfTestResult st;
    st.total = static_cast<int>(cases.size());
    for (const auto& pc : cases) {
        const Child c = runOverridden(sub, root, pc.ov);
        if (rejectedWith(c, pc.code)) {
            ++st.rejected;
        } else {
            st.errs.push_back("ERROR SELFTEST: planted case " + pc.desc + " accepted or wrongly reported (exit " +
                              std::to_string(c.exit) + ", expected ERROR " + pc.code + "): " + tail(c.lines, 300) + " ");
        }
    }
    return st;
}

int runMode(const std::string& sub, const fs::path& root, const Overrides& ov) {
    try {
        if (!ov.empty()) {
            const Child c = runOverridden(sub, root, ov);
            for (const auto& l : c.lines) std::cout << l << "\n";
            return c.exit;
        }
        Result r = evaluate(sub, root, ov);
        for (const auto& l : r.info) std::cout << l << "\n";
        for (const auto& l : r.errs) std::cout << l << "\n";
        const std::string name = testName(sub);
        if (!r.errs.empty()) {
            std::cout << name << ": FAILED (" << r.errs.size() << " errors)\n";
            return kExitDefects;
        }
        const SelfTestResult st = selfTestMode(sub, root);
        for (const auto& l : st.errs) std::cout << l << "\n";
        if (!st.errs.empty()) {
            std::cout << name << ": FAILED self-test " << st.rejected << "/" << st.total << " planted rejected\n";
            return kExitDefects;
        }
        std::cout << name << ": OK " << r.summary << "; self-test " << st.rejected << "/" << st.total
                  << " planted rejected\n";
        return kExitOk;
    } catch (const UsageError& e) {
        std::cout << "ERROR USAGE: " << e.what() << "\n";
        return kExitError;
    }
}

// ------------------------------------------------------------------------------------------------ evidence

std::optional<std::string> firstLine(const fs::path& p) {
    auto t = py::readText(p);
    if (!t) return std::nullopt;
    return py::strip(t->substr(0, t->find('\n')));
}

// `git rev-parse HEAD` without a process: .git folder or worktree file, symbolic HEAD, loose ref or packed-refs.
std::string headRevision(const fs::path& root) {
    std::error_code ec;
    fs::path gitDir = root / ".git";
    if (fs::is_regular_file(gitDir, ec)) {
        const auto l = firstLine(gitDir);
        if (!l || l->rfind("gitdir:", 0) != 0) return {};
        fs::path p = pathFromUtf8(py::strip(l->substr(7)));
        gitDir = p.is_absolute() ? p : (root / p);
    }
    fs::path commonDir = gitDir;
    if (const auto c = firstLine(gitDir / "commondir")) {
        const fs::path p = pathFromUtf8(*c);
        commonDir = p.is_absolute() ? p : (gitDir / p).lexically_normal();
    }
    auto head = firstLine(gitDir / "HEAD");
    if (!head) return {};
    if (head->rfind("ref:", 0) != 0) return *head;
    const std::string ref = py::strip(head->substr(4));
    for (const auto& base : {gitDir, commonDir})
        if (const auto v = firstLine(base / pathFromUtf8(ref)); v && !v->empty()) return *v;
    if (const auto packed = py::readText(commonDir / "packed-refs"))
        for (const auto& line : splitLines(*packed)) {
            const auto sp = line.find(' ');
            if (sp != std::string::npos && line.substr(sp + 1) == ref) return line.substr(0, sp);
        }
    return {};
}

std::string utcNow() {
    const std::time_t t = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm tm{};
#if defined(_MSC_VER)
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    char buf[40];
    std::strftime(buf, sizeof buf, "%Y-%m-%dT%H:%M:%S+00:00", &tm);
    return buf;
}

int runEvidence(const fs::path& root, const std::string& outArg) {
    fs::path out = pathFromUtf8(outArg);
    if (!out.is_absolute()) out = root / out;
    const fs::path logs = out.parent_path() / "logs";
    std::error_code ec;
    fs::create_directories(logs, ec);
    py::Value checks = py::Value::array();
    bool allPassed = true, allUnder10 = true;
    std::vector<std::string> printed;
    for (const char* sub : {"readme-status", "loopback", "engines", "spec215"}) {
        const auto t0 = std::chrono::steady_clock::now();
        std::ostringstream buffer;
        std::streambuf* old = std::cout.rdbuf(buffer.rdbuf());
        int exit = kExitError;
        try {
            exit = runMode(sub, root, {});
        } catch (...) {
        }
        std::cout.rdbuf(old);
        const double dur = py::round(std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(), 3);
        const std::string log = buffer.str();
        const fs::path lp = logs / (testName(sub) + ".log");
        putFile(lp, log);
        std::string result;
        for (const auto& l : splitLines(log))
            if (l.rfind(testName(sub) + ": ", 0) == 0) result = l;
        const std::string rel = relPosix(root, lp);
        py::Value c = py::Value::object();
        c.set("name", py::Value::string(ctestName(sub)));
        c.set("command", py::Value::string(std::string("mg_repo_check claims-docs ") + sub));
        c.set("exit_code", py::Value::integer(exit));
        c.set("duration_s", py::Value::real(dur));
        c.set("log", py::Value::string(rel.rfind("..", 0) == 0 ? utf8(lp) : rel));
        c.set("log_sha256", py::Value::string(mg::sha256Hex(std::string(log))));
        c.set("result_line", py::Value::string(result));
        checks.items().push_back(c);
        allPassed = allPassed && exit == 0;
        allUnder10 = allUnder10 && dur < 10;
        printed.push_back(ctestName(sub) + ": exit " + std::to_string(exit) + " " + py::floatRepr(dur) + "s " + result);
    }
    py::Value doc = py::Value::object();
    doc.set("feature", py::Value::string("MG-650"));
    doc.set("r6_id", py::Value::string("R6-247"));
    doc.set("revision", py::Value::string(headRevision(root)));
    doc.set("created_utc", py::Value::string(utcNow()));
    doc.set("checks", checks);
    doc.set("all_passed", py::Value::boolean(allPassed));
    doc.set("all_under_10s", py::Value::boolean(allUnder10));
    putFile(out, py::dumps(doc, 2) + "\n");
    for (const auto& l : printed) std::cout << l << "\n";
    std::cout << "evidence: " << utf8(out) << " all_passed=" << (allPassed ? "True" : "False") << "\n";
    return allPassed ? kExitOk : kExitDefects;
}

int run(const Context& ctx) {
    if (ctx.args.empty()) {
        std::cout << "claims-docs: mode required (readme-status|loopback|engines|spec215|evidence)\n";
        return kExitError;
    }
    const std::string sub = ctx.args[0];
    if (sub == "evidence") {
        std::string out;
        for (std::size_t i = 1; i < ctx.args.size(); ++i) {
            if (ctx.args[i] == "--out" && i + 1 < ctx.args.size()) out = ctx.args[++i];
            else {
                std::cout << "claims-docs evidence: unknown argument " << ctx.args[i] << "\n";
                return kExitError;
            }
        }
        if (out.empty()) {
            std::cout << "claims-docs evidence: --out FILE is required\n";
            return kExitError;
        }
        try {
            return runEvidence(ctx.root, out);
        } catch (const UsageError& e) {
            std::cout << "ERROR USAGE: " << e.what() << "\n";
            return kExitError;
        }
    }
    const auto opts = modeOptions().find(sub);
    if (opts == modeOptions().end()) {
        std::cout << "claims-docs: unknown mode " << sub << "\n";
        return kExitError;
    }
    Overrides ov;
    for (std::size_t i = 1; i < ctx.args.size(); ++i) {
        const std::string& a = ctx.args[i];
        const std::string key = a.rfind("--", 0) == 0 ? a.substr(2) : std::string();
        if (key.empty() || std::find(opts->second.begin(), opts->second.end(), key) == opts->second.end() ||
            i + 1 >= ctx.args.size()) {
            std::cout << "claims-docs " << sub << ": unknown or incomplete argument " << a << "\n";
            return kExitError;
        }
        ov[key] = ctx.args[++i];
    }
    return runMode(sub, ctx.root, ov);
}

// The planted cases of every mode (in-process), plus the real tree passing each check.
void selfTest(Cases& cases, const Context& ctx) {
    for (const char* sub : {"loopback", "engines", "spec215"}) {
        try {
            const Child real = runOverridden(sub, ctx.root, {});
            cases.expect(std::string(sub) + "/current-tree", real.exit == kExitOk, tail(real.lines, 300));
            TempTree tmp("mg650-st");
            for (const auto& pc : planted(sub, ctx.root, tmp.root())) {
                const Child c = runOverridden(sub, ctx.root, pc.ov);
                cases.expect(std::string(sub) + "/" + pc.desc, rejectedWith(c, pc.code),
                             "expected ERROR " + pc.code + ", got exit " + std::to_string(c.exit) + ": " + tail(c.lines, 300));
            }
        } catch (const std::exception& e) {
            cases.expect(std::string(sub) + "/planting", false, e.what());
        }
    }
}

}  // namespace

MG_REPO_CHECK(claims_docs, "claims-docs",
              "README status/loopback wording, engines determinism scope and spec 215 soft tempo vs the code (MG-650)", run,
              selfTest);

}  // namespace mg::repo_check
