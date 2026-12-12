// threat-model (CTest governance.threat_model, governance.threat_model_negative): MG-144 threat register checker and
// tool-surface policy. Port of scripts/threat_check.py (MG-848, R6-272) with the same rules, messages and rendering;
// the negative cases are those of the former tests/scripts/test_threat_check.py.
//   mg_repo_check threat-model [--root DIR] [--write] [--self-test] [--plant DIR]
// 1. Validates docs/lab/engineering/security/threat-register.json: required fields, STRIDE category, low/medium/high
//    scale, >= 20 threats covering all six categories and every required area; each implemented mitigation cites
//    registered CTest names (explicit `add_test(NAME x`/`mg_add_repo_check(NAME x`, `mg_add_qtest`, or a QtTest stem
//    tests/{unit,qt,gui,workspace_qt}/test_*.cpp, optionally `stem::function` which must exist as `void function(`);
//    each planned mitigation names a future feature MG-137..MG-301.
// 2. Regenerates tests/resources/generated/engineering/security/threat-model.md (--write) or fails STALE when it differs from the
//    register. The rendering is byte-identical to the Python renderer (its header still names that generator).
// 3. Surface policy over tool/orchestration/MGL/provider/AI code (comments and strings ignored): no command shell calls
//    ever; process launches and network transports only where surface_allowlist names the file, the call and a
//    justification; unused allowlist entries fail.
// Exit 0 clean, 1 problems (THREAT/REGISTER/STALE/SURFACE/ALLOWLIST lines), 2 IO or JSON error.
#include <iostream>
#include <map>
#include <regex>
#include <set>

#include "checks/gov_text.h"

namespace mg::repo_check {
namespace {

using py::Value;

constexpr const char* kRegister = "docs/lab/engineering/security/threat-register.json";
constexpr const char* kModel = "tests/resources/generated/engineering/security/threat-model.md";
const std::vector<std::pair<std::string, std::string>> kCategories = {
    {"S", "Spoofing"}, {"T", "Tampering"}, {"R", "Repudiation"}, {"I", "Information disclosure"},
    {"D", "Denial of service"}, {"E", "Elevation of privilege"}};
const char* const kAreas[] = {"prompts", "model-output", "tool-calls", "provider-endpoints", "secrets-logs",
                              "filesystem", "extensions-workers", "malformed-input", "supply-chain"};
const char* const kScale[] = {"low", "medium", "high"};
const char* const kFields[] = {"id", "category", "area", "asset", "entry_point", "threat", "likelihood", "impact",
                               "mitigations"};
constexpr int kMinThreats = 20;
const char* const kScanDirs[] = {"src/mgl", "src/orchestration", "src/mcp", "src/qt", "src/ai",
                                 "include/midigenesis/mgl", "include/midigenesis/orchestration",
                                 "include/midigenesis/mcp", "include/midigenesis/qt", "include/midigenesis/ai"};
const std::set<std::string> kSrcSuffixes = {".cpp", ".h", ".hpp", ".cc", ".cxx", ".inl"};

struct Surface {
    const char* kind;
    const char* label;  // nullptr: never allowlistable
    std::regex re;
};

const std::vector<Surface>& surface() {
    static const std::vector<Surface> s = {
        {"shell", nullptr, std::regex(R"(\b_?w?system\s*\()")},
        {"shell", nullptr, std::regex(R"(\b_?w?popen\s*\()")},
        {"shell", nullptr, std::regex(R"(\bShellExecute\w*)")},
        {"shell", nullptr, std::regex(R"(\bWinExec\b)")},
        {"process", "QProcess", std::regex(R"(\bQProcess\b)")},
        {"process", "CreateProcess", std::regex(R"(\bCreateProcess\w*)")},
        {"process", "spawn", std::regex(R"(\b_w?spawn[lv]p?e?\b)")},
        {"process", "exec", std::regex(R"(\b_w?exec[lv]p?e?\b)")},
        {"network", "socket", std::regex(R"(\bsocket\s*\(|\bWSAStartup\b|\bwinsock2?\.h\b|\bws2tcpip\.h\b)")},
        {"network", "QSocket", std::regex(R"(\bQ(Tcp|Udp|Ssl|Local)Socket\b|\bQ(Tcp|Local)Server\b)")},
        {"network", "QNetworkAccessManager", std::regex(R"(\bQNetworkAccessManager\b)")},
        {"network", "WinHttp", std::regex(R"(\bWinHttp\w*|\bInternetOpen\w*|\bwinhttp\.h\b|\bwininet\.h\b)")},
        {"network", "curl", std::regex(R"(\bcurl_\w+)")},
    };
    return s;
}

// Lines with // and /* */ comments removed, and string/char literals too unless keepStrings.
std::vector<std::string> stripCode(const std::string& text, bool keepStrings) {
    std::vector<std::string> out;
    bool inBlock = false;
    for (const auto& line : splitLines(text)) {
        std::string res;
        std::size_t i = 0;
        while (i < line.size()) {
            if (inBlock) {
                const auto j = line.find("*/", i);
                if (j == std::string::npos) break;
                inBlock = false;
                i = j + 2;
                continue;
            }
            if (line.compare(i, 2, "/*") == 0) {
                inBlock = true;
                i += 2;
                continue;
            }
            if (line.compare(i, 2, "//") == 0) break;
            const char ch = line[i];
            if (ch == '"' || ch == '\'') {
                std::size_t j = i + 1;
                while (j < line.size() && line[j] != ch) j += line[j] == '\\' ? 2 : 1;
                if (keepStrings) res += line.substr(i, j + 1 - i);
                else res += ' ';
                i = j + 1;
                continue;
            }
            res += ch;
            ++i;
        }
        out.push_back(res);
    }
    return out;
}

bool isOneOf(const Value* v, const char* const* begin, const char* const* end) {
    if (!v || !v->isStr()) return false;
    for (auto p = begin; p != end; ++p)
        if (v->str() == *p) return true;
    return false;
}

std::string str(const Value* v) { return v ? py::str(*v) : std::string("None"); }

struct Tests {
    std::set<std::string> names;
    std::map<std::string, fs::path> stems;
};

Tests registeredTests(const Context& ctx) {
    const fs::path& root = ctx.root;
    Tests t;
    static const std::regex addRe(R"((?:add_test|mg_add_repo_check)\s*\(\s*NAME\s+([A-Za-z0-9_.\-]+))");
    static const std::regex qtestRe(R"(mg_add_qtest\s*\(\s*(?:mg_\w+_tests\s+)?([A-Za-z0-9_.\-]+))");
    const auto skipped = [](const std::string& r) {
        return r.rfind("build/", 0) == 0 || r.rfind(".claude/", 0) == 0 || r.rfind("out/", 0) == 0;
    };
    std::vector<fs::path> cmakelists;
    for (const auto& r : listFiles(root, ctx.files)) {
        const auto slash = r.rfind('/');
        if ((slash == std::string::npos ? r : r.substr(slash + 1)) == "CMakeLists.txt") cmakelists.push_back(root / pathFromUtf8(r));
    }
    const auto addAll = [](const std::string& text, const std::regex& re, std::set<std::string>& into, bool noDollar) {
        for (std::sregex_iterator it(text.begin(), text.end(), re), end; it != end; ++it) {
            const std::string n = (*it)[1].str();
            if (!noDollar || n.empty() || n[0] != '$') into.insert(n);
        }
    };
    for (const auto& cm : cmakelists) {
        if (skipped(relPosix(root, cm))) continue;
        addAll(gov::readUniversal(cm), addRe, t.names, false);
    }
    std::vector<fs::path> all = cmakelists;
    for (const auto& p : gov::globExt(root / "tests", ".cmake")) all.push_back(p);
    for (const auto& p : gov::rglobFiles(root / "tests" / "repo_check"))
        if (gov::lowerAscii(gov::suffix(p)) == ".cmake") all.push_back(p);
    for (const auto& cm : all) {
        if (skipped(relPosix(root, cm))) continue;
        const std::string text = gov::readUniversal(cm);
        if (gov::suffix(cm) == ".cmake") addAll(text, addRe, t.names, false);
        addAll(text, qtestRe, t.names, true);
    }
    const auto stemsOf = [&](const fs::path& dir) {
        for (const auto& f : gov::globExt(dir, ".cpp")) {
            const std::string name = utf8(f.filename());
            if (gov::lowerAscii(name.substr(0, 5)) != "test_") continue;
            t.stems[utf8(f.stem())] = f;
        }
    };
    stemsOf(root / "tests" / "workspace_qt");
    for (const char* sub : {"unit", "qt", "gui"}) stemsOf(root / "tests" / sub);
    return t;
}

std::string regexEscape(const std::string& s) {
    std::string out;
    for (char c : s) {
        if (std::string_view("\\^$.|?*+()[]{}").find(c) != std::string_view::npos) out += '\\';
        out += c;
    }
    return out;
}

bool testExists(const std::string& name, const Tests& t) {
    const auto sep = name.find("::");
    if (sep != std::string::npos) {
        const auto it = t.stems.find(name.substr(0, sep));
        if (it == t.stems.end()) return false;
        const std::regex re("\\bvoid\\s+" + regexEscape(name.substr(sep + 2)) + "\\s*\\(");
        const std::string text = gov::readUniversal(it->second);
        return std::regex_search(text, re);
    }
    return t.names.count(name) || t.stems.count(name);
}

std::vector<Value> listOrEmpty(const Value* v) { return v && v->isArr() ? v->items() : std::vector<Value>{}; }

std::string effectiveStatus(const Value& t) {
    const auto ms = listOrEmpty(t.find("mitigations"));
    if (ms.empty()) return "planned";
    for (const auto& m : ms) {
        const Value* s = m.isObj() ? m.find("status") : nullptr;
        if (!s || !s->isStr() || s->str() != "implemented") return "planned";
    }
    return "implemented";
}

const Value* get(const Value& o, std::string_view k) { return o.isObj() ? o.find(k) : nullptr; }

std::string keyOf(const Value* v) { return v ? std::to_string(static_cast<int>(v->type())) + ":" + py::repr(*v) : "?"; }

void checkRegister(const Value& reg, const Context& ctx, std::vector<std::string>& problems) {
    const Tests tests = registeredTests(ctx);
    const Value* schema = get(reg, "schema");
    const Value* version = get(reg, "version");
    if (!(schema && schema->isStr() && schema->str() == "midigenesis.threat-register") ||
        !(version && py::eq(*version, Value::integer(1))))
        problems.push_back("REGISTER schema/version must be midigenesis.threat-register v1");
    const auto threats = listOrEmpty(get(reg, "threats"));
    std::set<std::string> seen;
    for (const auto& t : threats) {
        const Value* idv = get(t, "id");
        const std::string tid = idv ? py::str(*idv) : "?";
        const std::string key = idv ? keyOf(idv) : "3:'?'";
        if (seen.count(key)) problems.push_back("THREAT " + tid + " duplicate id");
        seen.insert(key);
        for (const char* f : kFields) {
            const Value* v = get(t, f);
            const bool empty = !v || v->isNull() || (v->isStr() && v->str().empty()) || (v->isArr() && v->size() == 0);
            if (empty) problems.push_back("THREAT " + tid + " missing field '" + f + "'");
        }
        const Value* cat = get(t, "category");
        bool catOk = false;
        for (const auto& [c, n] : kCategories) catOk = catOk || (cat && cat->isStr() && cat->str() == c);
        if (!catOk) problems.push_back("THREAT " + tid + " bad category '" + str(cat) + "'");
        const Value* area = get(t, "area");
        if (!isOneOf(area, std::begin(kAreas), std::end(kAreas)))
            problems.push_back("THREAT " + tid + " unknown area '" + str(area) + "'");
        for (const char* k : {"likelihood", "impact"}) {
            const Value* v = get(t, k);
            if (!isOneOf(v, std::begin(kScale), std::end(kScale)))
                problems.push_back("THREAT " + tid + " bad " + k + " '" + str(v) + "' (scale low/medium/high)");
        }
        const Value* mits = get(t, "mitigations");
        for (const auto& m : (mits && mits->truthy()) ? listOrEmpty(mits) : std::vector<Value>{}) {
            const Value* desc = get(m, "description");
            if (!desc || !desc->truthy()) problems.push_back("THREAT " + tid + " mitigation without description");
            const Value* st = get(m, "status");
            const std::string s = st && st->isStr() ? st->str() : std::string("\x01");
            if (s == "implemented") {
                const Value* tv = get(m, "tests");
                const auto names = (tv && tv->truthy()) ? listOrEmpty(tv) : std::vector<Value>{};
                if (names.empty()) problems.push_back("THREAT " + tid + " implemented mitigation cites no test");
                for (const auto& n : names) {
                    const std::string name = py::str(n);
                    if (!testExists(name, tests))
                        problems.push_back("THREAT " + tid + " test " + name + " is not a registered CTest");
                }
            } else if (s == "planned") {
                const Value* fv = get(m, "feature");
                const std::string feat = fv && fv->isStr() ? fv->str() : std::string();
                bool ok = feat.size() == 6 && feat.compare(0, 3, "MG-") == 0 &&
                          std::all_of(feat.begin() + 3, feat.end(), [](char c) { return c >= '0' && c <= '9'; });
                if (ok) {
                    const int num = std::stoi(feat.substr(3));
                    ok = num >= 137 && num <= 301;
                }
                if (!ok)
                    problems.push_back("THREAT " + tid + " planned mitigation needs feature MG-137..MG-301, got '" +
                                       (fv ? py::str(*fv) : std::string()) + "'");
            } else {
                problems.push_back("THREAT " + tid + " bad mitigation status '" + str(st) + "'");
            }
        }
    }
    if (static_cast<int>(threats.size()) < kMinThreats)
        problems.push_back("REGISTER needs at least " + std::to_string(kMinThreats) + " threats, has " +
                           std::to_string(threats.size()));
    for (const auto& [c, n] : kCategories) {
        bool any = false;
        for (const auto& t : threats) {
            const Value* v = get(t, "category");
            any = any || (v && v->isStr() && v->str() == c);
        }
        if (!any) problems.push_back("REGISTER no threat in category " + c);
    }
    for (const char* a : kAreas) {
        bool any = false;
        for (const auto& t : threats) {
            const Value* v = get(t, "area");
            any = any || (v && v->isStr() && v->str() == a);
        }
        if (!any) problems.push_back(std::string("REGISTER no threat in area ") + a);
    }
}

std::string renderModel(const Value& reg) {
    const auto threats = listOrEmpty(get(reg, "threats"));
    std::vector<const Value*> open;
    for (const auto& t : threats)
        if (effectiveStatus(t) == "planned") open.push_back(&t);
    std::vector<std::string> L = {
        "# MidiGenesis threat model", "",
        "Generated from `docs/lab/engineering/security/threat-register.json` by `mg_repo_check threat-model --write`.",
        "Do not edit by hand; CTest `governance.threat_model` fails when this file is stale.", "",
        "Likelihood and impact use a three-level scale (low, medium, high) for prioritising only; they are",
        "not a quantitative risk score. An entry's status is its weakest mitigation: it is `implemented` only",
        "when every mitigation is implemented and cites a registered automated test.", "",
        "## Trust boundaries", "",
        "| Boundary | Trusted side | Untrusted input |", "|---|---|---|",
        "| User and project files | application | project JSON, MIDI, MusicXML/import files, prompts |",
        "| Local model (LM Studio/Qwen) | application | model output over loopback HTTP |",
        "| Remote provider (Claude API) | application | responses, redirects, endpoint configuration |",
        "| Tool clients (MCP stdio) | tool server | tool requests and arguments |",
        "| Extensions and workers | host | manifests, child-process output, crashes |",
        "| Supply chain | repository | dependencies, model files, downloads |", "",
        "## Summary", "",
        "- Threats: " + std::to_string(threats.size()) + "; fully mitigated with tests: " +
            std::to_string(threats.size() - open.size()) + "; open (planned work remains): " + std::to_string(open.size()) + ".",
        ""};
    for (const auto& [c, name] : kCategories) {
        int count = 0;
        for (const auto& t : threats) {
            const Value* v = get(t, "category");
            count += (v && v->isStr() && v->str() == c) ? 1 : 0;
        }
        L.push_back("- " + name + " (" + c + "): " + std::to_string(count));
    }
    for (const char* s : {"", "## Register", "", "| ID | STRIDE | Area | Asset | Entry point | Threat | L | I | Status |",
                          "|---|---|---|---|---|---|---|---|---|"})
        L.push_back(s);
    const auto f = [](const Value& t, const char* k) { return str(get(t, k)); };
    for (const auto& t : threats)
        L.push_back("| " + f(t, "id") + " | " + f(t, "category") + " | " + f(t, "area") + " | " + f(t, "asset") + " | " +
                    f(t, "entry_point") + " | " + f(t, "threat") + " | " + f(t, "likelihood") + " | " + f(t, "impact") +
                    " | " + effectiveStatus(t) + " |");
    for (const char* s : {"", "## Mitigations", ""}) L.push_back(s);
    for (const auto& t : threats) {
        L.push_back("### " + f(t, "id") + ": " + f(t, "threat"));
        L.push_back("");
        const Value* mits = get(t, "mitigations");
        for (const auto& m : (mits && mits->truthy()) ? listOrEmpty(mits) : std::vector<Value>{}) {
            const Value* st = get(m, "status");
            if (st && st->isStr() && st->str() == "implemented") {
                std::string ev;
                const auto tv = listOrEmpty(get(m, "tests"));
                for (std::size_t i = 0; i < tv.size(); ++i) ev += (i ? ", `" : "`") + py::str(tv[i]) + "`";
                L.push_back("- implemented: " + f(m, "description") + " (tests: " + ev + ")");
            } else {
                L.push_back("- planned in " + f(m, "feature") + ": " + f(m, "description"));
            }
        }
        L.push_back("");
    }
    L.push_back("## Open risks");
    L.push_back("");
    if (!open.empty()) {
        for (const Value* t : open) {
            std::set<std::string> feats;
            for (const auto& m : listOrEmpty(get(*t, "mitigations"))) {
                const Value* st = get(m, "status");
                if (st && st->isStr() && st->str() == "planned") feats.insert(f(m, "feature"));
            }
            std::string fs;
            for (const auto& x : feats) fs += (fs.empty() ? "" : ", ") + x;
            L.push_back("- " + f(*t, "id") + " (" + f(*t, "area") + "): " + f(*t, "threat") + " \xE2\x80\x94 closes with " + fs);
        }
    } else {
        L.push_back("- none");
    }
    std::string dirs;
    for (const char* d : kScanDirs) dirs += (dirs.empty() ? "`" : ", `") + std::string(d) + "`";
    for (const std::string& s :
         {std::string(""), std::string("## Tool-surface allowlist"), std::string(""),
          std::string("Command shells are never allowed. These process launches and transports are the only ones permitted"),
          "in scanned code (" + dirs + "):", std::string(""), std::string("| File | Call | Justification |"),
          std::string("|---|---|---|")})
        L.push_back(s);
    for (const auto& a : listOrEmpty(get(reg, "surface_allowlist")))
        L.push_back("| `" + f(a, "file") + "` | `" + f(a, "call") + "` | " + f(a, "justification") + " |");
    L.push_back("");
    return gov::joinLines(L);
}

std::size_t checkSurface(const Value& reg, const fs::path& root, std::vector<std::string>& problems) {
    const auto allow = listOrEmpty(get(reg, "surface_allowlist"));
    std::set<std::string> labels;
    for (const auto& s : surface())
        if (s.label) labels.insert(s.label);
    std::set<std::size_t> used;
    const auto f = [](const Value& a, const char* k) { return str(get(a, k)); };
    for (const auto& a : allow) {
        const Value* j = get(a, "justification");
        if (!j || !j->truthy() || py::strip(py::str(*j)).empty())
            problems.push_back("ALLOWLIST " + f(a, "file") + " " + f(a, "call") + " missing justification");
        const Value* c = get(a, "call");
        if (!(c && c->isStr() && labels.count(c->str())))
            problems.push_back("ALLOWLIST " + f(a, "file") + " " + f(a, "call") + " is not an allowlistable call");
    }
    static const std::regex shellString(
        R"re("[^"]*(\bcmd\.exe\b|\bcmd\s+/c\b|\bpowershell(\.exe)?\b|\bpwsh(\.exe)?\b|/bin/(ba)?sh\b|\bbash(\.exe)?\b)[^"]*")re",
        std::regex::icase);
    std::size_t files = 0;
    for (const char* base : kScanDirs) {
        for (const auto& p : gov::rglobFiles(root / pathFromUtf8(base))) {
            if (!kSrcSuffixes.count(gov::lowerAscii(gov::suffix(p)))) continue;
            ++files;
            const std::string rel = relPosix(root, p);
            const std::string text = gov::readUniversal(p);
            const auto kept = stripCode(text, true);
            for (std::size_t n = 0; n < kept.size(); ++n) {
                std::smatch m;
                if (kept[n].find('"') != std::string::npos && std::regex_search(kept[n], m, shellString))
                    problems.push_back("SURFACE " + rel + ":" + std::to_string(n + 1) + " shell " + m[1].str() +
                                       " in string literal");
            }
            const auto code = stripCode(text, false);
            for (std::size_t n = 0; n < code.size(); ++n) {
                for (const auto& s : surface()) {
                    std::smatch m;
                    if (!std::regex_search(code[n], m, s.re)) continue;
                    std::optional<std::size_t> hit;
                    if (s.label)
                        for (std::size_t i = 0; i < allow.size(); ++i) {
                            const Value* af = get(allow[i], "file");
                            const Value* ac = get(allow[i], "call");
                            if (af && af->isStr() && af->str() == rel && ac && ac->isStr() && ac->str() == s.label) {
                                hit = i;
                                break;
                            }
                        }
                    if (hit) {
                        used.insert(*hit);
                        continue;
                    }
                    problems.push_back("SURFACE " + rel + ":" + std::to_string(n + 1) + " " + s.kind + " " +
                                       py::strip(m[0].str()));
                }
            }
        }
    }
    for (std::size_t i = 0; i < allow.size(); ++i)
        if (!used.count(i))
            problems.push_back("ALLOWLIST " + f(allow[i], "file") + " " + f(allow[i], "call") +
                               " unused (no matching call; remove it)");
    return files;
}

int run(const Context& ctx);

int runCheck(const Context& ctx, bool write) {
    const auto text = py::readText(ctx.root / pathFromUtf8(kRegister));
    std::string err;
    std::optional<Value> reg;
    if (text) reg = py::loads(*text, &err);
    if (!text) err = "[Errno 2] No such file or directory: '" + std::string(kRegister) + "'";
    if (!reg) {
        std::cout << "cannot read register: " << err << "\n";
        return kExitError;
    }
    std::vector<std::string> problems;
    checkRegister(*reg, ctx, problems);
    const std::string model = renderModel(*reg);
    const fs::path mpath = ctx.root / pathFromUtf8(kModel);
    if (write) {
        py::writeText(mpath, model);
    } else {
        const auto current = py::readText(mpath);
        if (!current || *current != model)
            problems.push_back(std::string("STALE ") + kModel + " differs from the register; run with --write");
    }
    const std::size_t files = checkSurface(*reg, ctx.root, problems);
    for (const auto& p : problems) std::cout << p << "\n";
    if (!problems.empty()) {
        std::cout << problems.size() << " threat-model problem(s)\n";
        return kExitDefects;
    }
    std::cout << "threat model clean (" << listOrEmpty(get(*reg, "threats")).size() << " threats, " << files
              << " scanned files, " << listOrEmpty(get(*reg, "surface_allowlist")).size() << " allowlist entries)\n";
    return kExitOk;
}

// ---- planted cases (the former tests/scripts/test_threat_check.py) ----

Value makeRegister() {
    const char* cats[] = {"S", "T", "R", "I", "D", "E"};
    Value threats = Value::array();
    for (int i = 0; i < 20; ++i) {
        char id[8];
        std::snprintf(id, sizeof id, "T%02d", i + 1);
        Value t = Value::object();
        t.set("id", Value::string(id));
        t.set("category", Value::string(cats[i % 6]));
        t.set("area", Value::string(kAreas[i % 9]));
        t.set("asset", Value::string("project"));
        t.set("entry_point", Value::string("prompt box"));
        t.set("threat", Value::string("threat " + std::to_string(i)));
        t.set("likelihood", Value::string("medium"));
        t.set("impact", Value::string("high"));
        Value m = Value::object();
        if (i % 2 == 0) {
            m.set("description", Value::string("guarded"));
            m.set("status", Value::string("implemented"));
            m.set("tests", Value::array({Value::string("test_foo::bar"), Value::string("governance.x")}));
        } else {
            m.set("description", Value::string("later"));
            m.set("status", Value::string("planned"));
            m.set("feature", Value::string("MG-196"));
        }
        t.set("mitigations", Value::array({m}));
        threats.push(t);
    }
    Value reg = Value::object();
    reg.set("schema", Value::string("midigenesis.threat-register"));
    reg.set("version", Value::integer(1));
    reg.set("scale", Value::array({Value::string("low"), Value::string("medium"), Value::string("high")}));
    Value a = Value::object();
    a.set("file", Value::string("src/qt/worker.cpp"));
    a.set("call", Value::string("QProcess"));
    a.set("justification", Value::string("starts the manifest-approved worker host"));
    reg.set("surface_allowlist", Value::array({a}));
    reg.set("threats", threats);
    return reg;
}

void writeRegister(const fs::path& d, const Value& reg, bool regen) {
    gov::writeFile(d, kRegister, py::dumps(reg, 2, true));
    if (regen) gov::writeFile(d, kModel, renderModel(reg));
}

// setUp of the harness: the base tree, the register and the generated model; then the case's change.
gov::Plant plant(const std::string& name, int want, std::vector<std::string> needles,
                 std::function<void(Value&)> editReg = nullptr, std::function<void(const fs::path&)> editTree = nullptr,
                 bool regen = true) {
    return {name,
            [=](const fs::path& d, const fs::path&) {
                gov::writeFile(d, "tests/CMakeLists.txt", "add_test(NAME governance.x COMMAND x)\n");
                gov::writeFile(d, "tests/unit/test_foo.cpp", "class T { private slots:\n    void bar();\n};\nvoid T::bar() {}\n");
                gov::writeFile(d, "src/qt/worker.cpp", "#include <QProcess>\nauto p = std::make_unique<QProcess>();\n");
                gov::writeFile(d, "src/mgl/ok.cpp", "int f() { return 1; }\n");
                Value reg = makeRegister();
                writeRegister(d, reg, true);
                if (editReg) {
                    editReg(reg);
                    writeRegister(d, reg, regen);
                }
                if (editTree) editTree(d);
            },
            want,
            std::move(needles)};
}

Value& threat(Value& reg, int i) { return reg["threats"].at(i); }
Value& mitigation(Value& reg, int i) { return threat(reg, i)["mitigations"].at(0); }

std::vector<gov::Plant> plants() {
    using P = std::vector<std::string>;
    std::vector<gov::Plant> p;
    p.push_back(plant("clean_passes", 0, P{"threat model clean"}));
    p.push_back(plant("missing_test_named", 1, P{"THREAT T01", "test_nothere"},
                      [](Value& r) { mitigation(r, 0).set("tests", Value::array({Value::string("test_nothere")})); }));
    p.push_back(plant("missing_test_function_named", 1, P{"THREAT T01", "test_foo::gone"},
                      [](Value& r) { mitigation(r, 0).set("tests", Value::array({Value::string("test_foo::gone")})); }));
    p.push_back(plant("implemented_without_tests", 1, P{"THREAT T01"},
                      [](Value& r) { mitigation(r, 0).set("tests", Value::array()); }));
    p.push_back(plant("planned_needs_valid_feature", 1, P{"THREAT T02", "MG-136"},
                      [](Value& r) { mitigation(r, 1).set("feature", Value::string("MG-136")); }));
    p.push_back(plant("planned_feature_missing", 1, P{"THREAT T02"}, [](Value& r) { mitigation(r, 1).erase("feature"); }));
    p.push_back(plant("missing_field", 1, P{"THREAT T03", "asset"}, [](Value& r) { threat(r, 2).erase("asset"); }));
    p.push_back(plant("bad_category", 1, P{"THREAT T03", "category"},
                      [](Value& r) { threat(r, 2).set("category", Value::string("X")); }));
    p.push_back(plant("bad_scale", 1, P{"THREAT T03", "likelihood"},
                      [](Value& r) { threat(r, 2).set("likelihood", Value::string("critical")); }));
    p.push_back(plant("too_few_entries", 1, P{"at least 20"}, [](Value& r) { r["threats"].items().resize(19); }));
    p.push_back(plant("missing_category_coverage", 1, P{"category R"}, [](Value& r) {
        for (auto& t : r["threats"].items())
            if (t["category"].str() == "R") t.set("category", Value::string("S"));
    }));
    p.push_back(plant("missing_area_coverage", 1, P{"supply-chain"}, [](Value& r) {
        for (auto& t : r["threats"].items())
            if (t["area"].str() == "supply-chain") t.set("area", Value::string("prompts"));
    }));
    p.push_back(plant("duplicate_id", 1, P{"duplicate", "T01"}, [](Value& r) { threat(r, 1).set("id", Value::string("T01")); }));
    p.push_back(plant("stale_model", 1, P{"STALE"},
                      [](Value& r) { threat(r, 0).set("threat", Value::string("changed wording")); }, nullptr, false));
    p.push_back(plant("model_shows_weakest_status", 0, P{}, [](Value& r) {
        Value m = Value::object();
        m.set("description", Value::string("more"));
        m.set("status", Value::string("planned"));
        m.set("feature", Value::string("MG-169"));
        threat(r, 0)["mitigations"].push(m);
    }));
    p.push_back(plant("seeded_shell_call", 1, P{"SURFACE src/orchestration/bad.cpp:1", "system("}, nullptr,
                      [](const fs::path& d) { gov::writeFile(d, "src/orchestration/bad.cpp", "void f(){ system(\"cmd /c dir\"); }\n"); }));
    p.push_back(plant("seeded_unallowlisted_process", 1, P{"SURFACE src/mcp/tool.cpp:", "QProcess"}, nullptr,
                      [](const fs::path& d) { gov::writeFile(d, "src/mcp/tool.cpp", "#include <QProcess>\nvoid f(){ QProcess p; }\n"); }));
    p.push_back(plant("seeded_raw_socket", 1, P{"SURFACE src/ai/net.cpp:", "socket("}, nullptr, [](const fs::path& d) {
        gov::writeFile(d, "src/ai/net.cpp", "#include <winsock2.h>\nint f(){ return socket(2,1,0); }\n");
    }));
    p.push_back(plant("shell_program_string_in_allowlisted_file", 1, P{"SURFACE src/qt/worker.cpp:2", "shell"}, nullptr,
                      [](const fs::path& d) {
                          gov::writeFile(d, "src/qt/worker.cpp",
                                         "#include <QProcess>\nvoid f(){ QProcess p; p.start(\"powershell.exe\", {}); }\n");
                      }));
    p.push_back(plant("commented_and_string_ignored", 0, P{}, nullptr, [](const fs::path& d) {
        gov::writeFile(d, "src/mgl/c.cpp", "// system(\"x\");\n/* QProcess p; */\nconst char* s = \"QTcpSocket\";\n");
    }));
    p.push_back(plant("allowlist_needs_justification", 1, P{"ALLOWLIST", "justification"},
                      [](Value& r) { r["surface_allowlist"].at(0).set("justification", Value::string("")); }));
    p.push_back(plant("unused_allowlist_entry", 1, P{"ALLOWLIST", "src/qt/gone.cpp"}, [](Value& r) {
        Value a = Value::object();
        a.set("file", Value::string("src/qt/gone.cpp"));
        a.set("call", Value::string("QProcess"));
        a.set("justification", Value::string("old"));
        r["surface_allowlist"].push(a);
    }));
    p.push_back(plant("gui_not_scanned", 0, P{}, nullptr,
                      [](const fs::path& d) { gov::writeFile(d, "src/gui/ok.cpp", "QProcess p;\n"); }));
    return p;
}

int run(const Context& ctx) {
    if (const auto dir = gov::plantDir(ctx)) return gov::writePlants(plants(), *dir, ctx.root, "threat-model");
    return runCheck(ctx, gov::hasArg(ctx, "--write"));
}

void selfTest(Cases& c, const Context& ctx) {
    gov::runPlants(c, plants(), ctx.root, &run);
    // test_model_shows_weakest_status: the T01 row of the generated model shows the weakest status.
    Value reg = makeRegister();
    Value m = Value::object();
    m.set("description", Value::string("more"));
    m.set("status", Value::string("planned"));
    m.set("feature", Value::string("MG-169"));
    threat(reg, 0)["mitigations"].push(m);
    bool row = false;
    for (const auto& l : splitLines(renderModel(reg)))
        if (l.rfind("| T01 ", 0) == 0) row = l.find("planned") != std::string::npos;
    c.expect("model_row_weakest_status", row, "T01 row does not show planned");
    // --write writes the model the check then accepts.
    TempTree t("threat_write");
    gov::writeFile(t.root(), "tests/CMakeLists.txt", "add_test(NAME governance.x COMMAND x)\n");
    gov::writeFile(t.root(), "tests/unit/test_foo.cpp", "void T::bar() {}\nvoid bar();\n");
    gov::writeFile(t.root(), "src/qt/worker.cpp", "auto p = std::make_unique<QProcess>();\n");
    writeRegister(t.root(), makeRegister(), false);
    Context w;
    w.root = t.root();
    w.args = {"--write"};
    const auto o1 = runCaptured(&run, w);
    w.args.clear();
    const auto o2 = runCaptured(&run, w);
    c.expect("write_then_clean", o1.exit == 0 && o2.exit == 0 && o2.contains("threat model clean"),
             "--write did not produce an accepted model");
}

}  // namespace

MG_REPO_CHECK(threat_model, "threat-model", "MG-144 threat register, generated threat model and tool-surface policy", run,
              selfTest);

}  // namespace mg::repo_check
