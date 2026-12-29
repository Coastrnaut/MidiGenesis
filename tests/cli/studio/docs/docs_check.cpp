// MG-738: studio CLI guide and experiment cookbook checks. Qt-free; offline (recipes use only offline runs,
// the mock provider and replay; 0 USD). Contract: specs/738-mg-738-studio-cli-guide-and-experiment-cookbook/contracts/docs-check.md.
//   r6_cli_docs_check docs <root>                                          governance.r6_cli_docs
//   r6_cli_docs_check cookbook <midigenesis_ws|none> <root> <work> <transcript>   docs.r6_cli_cookbook_runs
// Prints "DOCS <kind> <detail>" per defect and "r6_cli_docs_check: OK <mode> ..." on success; mode cookbook prints
// "skip: ..." first when midigenesis_ws is absent (Qt-free core build).
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "studio_catalog.h"
#include "studio_core.h"

namespace fs = std::filesystem;
using mg::Json;
namespace st = mg::studio;

namespace {

constexpr const char* kGuide = "docs/cli/README.md";
constexpr const char* kCookbook = "docs/cli/README.md";
// The experiment cookbook is folded into the CLI page under this heading, its headings one level lower (owner
// decision 97, phase 2 wave 1); its recipes are read from that part only.
constexpr const char* kCookbookPart = "## Reference: Studio CLI experiment cookbook";
const std::vector<std::string> kFamilies = {"ablation", "calibration", "persistence", "edit-contracts", "provider-fault-grid", "album"};

int g_defects = 0;
void defect(const std::string& kind, const std::string& detail) {
    ++g_defects;
    std::printf("DOCS %s %s\n", kind.c_str(), detail.c_str());
}

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    std::string s = ss.str(), o;
    for (char c : s)
        if (c != '\r') o += c;
    return o;
}
void writeFile(const fs::path& p, const std::string& s) {
    std::ofstream o(p, std::ios::binary);
    o << s;
}
std::vector<std::string> lines(const std::string& text) {
    std::vector<std::string> out;
    std::istringstream in(text);
    for (std::string l; std::getline(in, l);) out.push_back(l);
    return out;
}
std::string trim(const std::string& s) {
    const auto b = s.find_first_not_of(" \t");
    if (b == std::string::npos) return {};
    return s.substr(b, s.find_last_not_of(" \t") - b + 1);
}

// The table rows (cells) under the first heading equal to `heading`, up to the next heading of any level.
std::vector<std::vector<std::string>> tableUnder(const std::vector<std::string>& ls, const std::string& heading) {
    std::vector<std::vector<std::string>> rows;
    bool in = false;
    for (const auto& l : ls) {
        if (l.rfind("#", 0) == 0) {
            if (in) break;
            in = trim(l) == heading;
            continue;
        }
        if (!in || l.rfind("|", 0) != 0) continue;
        std::vector<std::string> cells;
        std::string cur;
        for (std::size_t i = 1; i < l.size(); ++i) {
            if (l[i] == '|') {
                cells.push_back(trim(cur));
                cur.clear();
            } else {
                cur += l[i];
            }
        }
        if (!cells.empty() && cells[0].find("---") == std::string::npos) rows.push_back(cells);
    }
    if (!rows.empty()) rows.erase(rows.begin());  // the header row
    return rows;
}
std::string unquote(std::string s) {
    if (s.size() >= 2 && s.front() == '`' && s.back() == '`') s = s.substr(1, s.size() - 2);
    return s;
}

// ---------------- recipes ----------------
struct RecipeLine {
    int number = 0;
    std::string text;
    std::vector<std::string> args;  // after "midigenesis_ws"
    int exit = -1;
    std::vector<std::pair<std::string, std::string>> checks;  // json path, value
};
struct Recipe {
    std::string family;
    std::vector<std::pair<std::string, std::string>> files;  // name, content
    std::vector<RecipeLine> lines;
};

std::vector<std::string> splitArgs(const std::string& s) {
    std::vector<std::string> out;
    std::string cur;
    bool quoted = false, any = false;
    for (char c : s) {
        if (c == '"') {
            quoted = !quoted;
            any = true;
        } else if ((c == ' ' || c == '\t') && !quoted) {
            if (any) out.push_back(cur);
            cur.clear();
            any = false;
        } else {
            cur += c;
            any = true;
        }
    }
    if (any) out.push_back(cur);
    return out;
}

// Fenced blocks with info `sh recipe=<family>` (command lines), `jsonl file=<name>` or `json file=<name>` (files of
// the recipe that follows or precedes them in the same `### ` section).
// The cookbook part of the CLI page: from kCookbookPart to the next `## ` heading (empty lines before it, so line
// numbers match the page).
std::string cookbookPart(const std::string& page) {
    const auto ls = lines(page);
    std::string out;
    bool in = false, fence = false;
    for (const auto& l : ls) {
        if (trim(l).rfind("```", 0) == 0) fence = !fence;
        if (!fence && l == kCookbookPart) in = true;
        else if (in && !fence && l.rfind("## ", 0) == 0) break;
        out += (in ? l : std::string()) + "\n";
    }
    return out;
}

std::vector<Recipe> parseCookbook(const std::string& page) {
    std::vector<Recipe> out;
    const auto ls = lines(cookbookPart(page));
    std::vector<std::pair<std::string, std::string>> pendingFiles;
    for (std::size_t i = 0; i < ls.size(); ++i) {
        const std::string l = trim(ls[i]);
        if (l.rfind("#### ", 0) == 0) pendingFiles.clear();  // a recipe section (### before the fold)
        if (l.rfind("```", 0) != 0 || l.size() == 3) continue;
        const std::string info = l.substr(3);
        std::vector<std::string> body;
        std::size_t j = i + 1;
        for (; j < ls.size() && trim(ls[j]).rfind("```", 0) != 0; ++j) body.push_back(ls[j]);
        const std::size_t start = i + 1;
        i = j;
        const auto eq = info.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = info.substr(0, eq), value = trim(info.substr(eq + 1));
        if (key == "jsonl file" || key == "json file") {
            std::string content;
            for (const auto& b : body) content += b + "\n";
            pendingFiles.push_back({value, content});
            continue;
        }
        if (key != "sh recipe") continue;
        Recipe r;
        r.family = value;
        r.files = pendingFiles;
        for (std::size_t k = 0; k < body.size(); ++k) {
            const std::string t = trim(body[k]);
            if (t.empty()) continue;
            RecipeLine rl;
            rl.number = static_cast<int>(start + k + 1);
            rl.text = t;
            const auto hash = t.find(" # exit ");
            if (hash == std::string::npos) {
                defect("recipe", r.family + " line " + std::to_string(rl.number) + " has no `# exit N`: " + t);
                continue;
            }
            auto words = splitArgs(t.substr(0, hash));
            if (words.empty() || words[0] != "midigenesis_ws") {
                defect("recipe", r.family + " line " + std::to_string(rl.number) + " does not start with midigenesis_ws");
                continue;
            }
            rl.args.assign(words.begin() + 1, words.end());
            auto tail = splitArgs(t.substr(hash + 8));
            if (tail.empty() || tail[0].find_first_not_of("0123456789") != std::string::npos) {
                defect("recipe", r.family + " line " + std::to_string(rl.number) + " has no exit number");
                continue;
            }
            rl.exit = std::stoi(tail[0]);
            for (std::size_t m = 1; m < tail.size(); ++m) {
                const auto e = tail[m].find('=');
                if (e != std::string::npos) rl.checks.push_back({tail[m].substr(0, e), tail[m].substr(e + 1)});
            }
            r.lines.push_back(rl);
        }
        // files written after the command block in the same section belong to it too
        out.push_back(r);
    }
    return out;
}

// The studio command of a recipe line (longest registered word sequence after "studio"), or "" when the line is not
// a studio command (for example `midigenesis_ws import`).
std::string studioCommand(const std::vector<std::string>& args, const std::set<std::string>& commands, std::string* tried = nullptr) {
    if (args.empty() || args[0] != "studio") return {};
    std::string best, cur;
    for (std::size_t i = 1; i < args.size() && i < 4; ++i) {
        if (args[i].rfind("--", 0) == 0) break;
        cur += (cur.empty() ? "" : " ") + args[i];
        if (commands.count(cur)) best = cur;
    }
    if (tried) *tried = cur;
    return best;
}

int modeDocs(const fs::path& root) {
    const auto guide = lines(readFile(root / kGuide));
    std::set<std::string> commands;
    for (const auto& r : st::builtinRegistry().rows()) commands.insert(r.name);

    // Command index.
    std::set<std::string> listed;
    for (const auto& row : tableUnder(guide, "### Command index")) {
        std::string c = unquote(row[0]);
        if (c.rfind("studio ", 0) != 0) {
            defect("unknown", "command index row '" + row[0] + "' does not name `studio <command>`");
            continue;
        }
        c = c.substr(7);
        if (!commands.count(c)) defect("unknown", "the guide lists `studio " + c + "`, which is not a studio command");
        if (row.size() < 3 || row[1].empty() || row[2].find("command-catalog.md#") == std::string::npos)
            defect("undocumented", "`studio " + c + "` needs a purpose and a catalog link");
        if (!listed.insert(c).second) defect("unknown", "`studio " + c + "` is listed twice");
    }
    for (const auto& c : commands)
        if (!listed.count(c)) defect("undocumented", "`studio " + c + "` is missing from the guide's command index");

    // Error codes, both ways.
    std::map<std::string, int> documented;
    for (const auto& row : tableUnder(guide, "## Error codes"))
        if (row.size() >= 2) documented[unquote(row[0])] = std::atoi(row[1].c_str());
    std::map<std::string, int> live;
    for (const auto& e : st::studioErrorCodes()) live[std::string(e.code)] = e.exit;
    for (const auto& [c, x] : live) {
        auto it = documented.find(c);
        if (it == documented.end()) defect("error_code", c + " (exit " + std::to_string(x) + ") is missing from the guide");
        else if (it->second != x) defect("error_code", c + ": the guide says exit " + std::to_string(it->second) + ", the command table " + std::to_string(x));
    }
    for (const auto& [c, x] : documented)
        if (!live.count(c)) defect("error_code", "the guide lists " + c + ", which the command table does not have");

    // Exit table.
    std::map<int, std::string> keys;
    for (const auto& row : tableUnder(guide, "## Exit codes"))
        if (row.size() >= 2) keys[std::atoi(row[0].c_str())] = row[1];
    for (const auto& e : st::exitTable())
        if (keys[e.code] != std::string(e.key)) defect("exit_table", "exit " + std::to_string(e.code) + " must have key " + std::string(e.key));

    // MG-3548 FR-005: every option of a studio command line that a page shows is one that the command takes today.
    int shown = 0;
    std::vector<fs::path> pages = {root / kGuide};
    for (const auto& f : fs::directory_iterator(root / "docs/guides"))
        if (f.path().extension() == ".md") pages.push_back(f.path());
    for (const auto& page : pages) {
        int number = 0;
        for (const auto& raw : lines(readFile(page))) {
            ++number;
            std::string l = trim(raw);
            if (l.rfind("$ ", 0) == 0) l = l.substr(2);
            if (l.rfind("midigenesis_ws studio ", 0) != 0) continue;
            l = l.substr(0, l.find(" # "));
            for (char& ch : l)
                if (ch == '[' || ch == ']' || ch == '|' || ch == '(' || ch == ')') ch = ' ';  // a form such as [--a X | --b]
            auto words = splitArgs(l);
            words.erase(words.begin());
            const st::CommandRow* row = st::builtinRegistry().find(studioCommand(words, commands));
            if (!row) continue;
            std::map<std::string, std::vector<std::string>> options;
            for (std::size_t i = 0; i < words.size(); ++i)
                if (words[i].rfind("--", 0) == 0) {
                    const bool value = i + 1 < words.size() && words[i + 1].rfind("--", 0) != 0;
                    options[words[i].substr(2)].push_back(value ? words[i + 1] : "true");
                }
            Json params = Json::object();
            if (const auto taken = st::takeOptions(*row, options, false, params); !taken.ok())
                defect("option", mg::pathToUtf8(page.filename()) + " line " + std::to_string(number) + ": " + taken.error().message);
            ++shown;
        }
    }
    if (shown < 30) defect("option", "only " + std::to_string(shown) + " studio command lines were found in the pages");

    // Cookbook: families, command names, providers.
    const auto recipes = parseCookbook(readFile(root / kCookbook));
    std::map<std::string, int> fam;
    int recipeLines = 0;
    for (const auto& r : recipes) {
        ++fam[r.family];
        for (const auto& l : r.lines) {
            ++recipeLines;
            std::string tried;
            if (!l.args.empty() && l.args[0] == "studio" && studioCommand(l.args, commands, &tried).empty())
                defect("unknown", r.family + " line " + std::to_string(l.number) + " names `studio " + tried + "`, which is not a studio command");
            for (std::size_t i = 0; i + 1 < l.args.size(); ++i)
                if (l.args[i] == "--provider" && l.args[i + 1].rfind("mock:", 0) != 0 && l.args[i + 1].rfind("replay:", 0) != 0)
                    defect("provider", r.family + " line " + std::to_string(l.number) + " uses provider " + l.args[i + 1] + " (only mock: and replay: run)");
        }
    }
    for (const auto& f : kFamilies)
        if (fam[f] != 1) defect("recipe", "family " + f + " has " + std::to_string(fam[f]) + " recipes (want exactly 1)");
    for (const auto& [f, n] : fam)
        if (std::find(kFamilies.begin(), kFamilies.end(), f) == kFamilies.end()) defect("recipe", "unknown family " + f);

    if (g_defects) {
        std::printf("r6_cli_docs_check: FAILED docs (%d defects)\n", g_defects);
        return 1;
    }
    std::printf("r6_cli_docs_check: OK docs commands=%zu codes=%zu recipes=%zu lines=%d\n", listed.size(), documented.size(), recipes.size(), recipeLines);
    return 0;
}

// ---------------- mode cookbook ----------------
std::string quoteArg(const std::string& s) {
    std::string o = "\"";
    for (char ch : s) {
        if (ch == '"') o += "\\\"";
        else o += ch;
    }
    return o + "\"";
}
struct Proc {
    int exit = -1;
    std::string out;
    Json env;
};
Proc runProc(const std::string& exe, const std::vector<std::string>& args, const fs::path& cwd) {
    std::string cmd = quoteArg(exe);
    for (const auto& a : args) cmd += " " + quoteArg(a);
    const fs::path errFile = cwd / "stderr.txt";
    Proc r;
    std::error_code ec;
    const fs::path before = fs::current_path(ec);
    fs::current_path(cwd, ec);
#ifdef _WIN32
    FILE* p = _popen(("\"" + cmd + " 2>" + quoteArg(errFile.string()) + "\"").c_str(), "rb");
#else
    FILE* p = popen((cmd + " 2>" + quoteArg(errFile.string())).c_str(), "r");
#endif
    if (p) {
        char buf[8192];
        std::size_t n;
        while ((n = std::fread(buf, 1, sizeof buf, p)) > 0) r.out.append(buf, n);
#ifdef _WIN32
        r.exit = _pclose(p);
#else
        const int s = pclose(p);
        r.exit = WIFEXITED(s) ? WEXITSTATUS(s) : -1;
#endif
    }
    fs::current_path(before, ec);
    auto j = Json::parse(r.out);
    if (j.ok()) r.env = j.value();
    return r;
}
std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    for (std::size_t p = s.find(from); p != std::string::npos; p = s.find(from, p + to.size())) s.replace(p, from.size(), to);
    return s;
}
std::string valueText(const Json& v) {
    if (v.isString()) return v.asString();
    return v.dump();
}
const Json* atPath(const Json& root, const std::string& path) {
    const Json* cur = &root;
    std::size_t pos = 0;
    while (pos <= path.size()) {
        std::size_t dot = path.find('.', pos);
        if (dot == std::string::npos) dot = path.size();
        const std::string key = path.substr(pos, dot - pos);
        if (cur->isArray()) {
            if (key.empty() || key.find_first_not_of("0123456789") != std::string::npos) return nullptr;
            const std::size_t i = std::stoul(key);
            if (i >= cur->size()) return nullptr;
            cur = &cur->asArray()[i];
        } else if (cur->isObject() && cur->contains(key)) {
            cur = &(*cur)[key];
        } else {
            return nullptr;
        }
        pos = dot + 1;
    }
    return cur;
}

int modeCookbook(const std::string& wsArg, const fs::path& root, const fs::path& work, const fs::path& transcriptFile) {
    std::error_code ec;
    if (wsArg == "none" || !fs::exists(mg::pathFromUtf8(wsArg), ec)) {
        std::printf("skip: midigenesis_ws is not built in this configuration (Qt-free core build)\n");
        std::printf("r6_cli_docs_check: OK cookbook\n");
        return 0;
    }
    const auto recipes = parseCookbook(readFile(root / kCookbook));
    // Each line runs with its recipe's folder as the working directory, so the program path must not be relative.
    const std::string wsExe = mg::pathToUtf8(fs::absolute(mg::pathFromUtf8(wsArg), ec));
    const std::string songs = mg::pathToUtf8(fs::absolute(root / "tests/fixtures/r6/main/songs"));
    const std::string mocks = mg::pathToUtf8(fs::absolute(root / "tests/cli/studio/provider/fixtures"));
    std::ostringstream t;
    t << "# docs.r6_cli_cookbook_runs transcript (MG-738): recipe, line -> exit, error code, value checks\n";
    int total = 0, failures = 0;
    for (const auto& r : recipes) {
        const fs::path dir = fs::absolute(work / r.family);
        fs::remove_all(dir, ec);
        fs::create_directories(dir, ec);
        const std::string w = mg::pathToUtf8(dir);
        for (const auto& [name, content] : r.files) writeFile(dir / mg::pathFromUtf8(name), replaceAll(replaceAll(replaceAll(content, "{work}", w), "{songs}", songs), "{mocks}", mocks));
        for (const auto& l : r.lines) {
            std::vector<std::string> args;
            for (const auto& a : l.args) args.push_back(replaceAll(replaceAll(replaceAll(a, "{work}", w), "{songs}", songs), "{mocks}", mocks));
            const Proc p = runProc(wsExe, args, dir);
            ++total;
            const std::string code = p.env["error"]["code"].asString();
            std::string checks;
            bool ok = p.exit == l.exit;
            for (const auto& [path, want] : l.checks) {
                const Json* v = atPath(p.env, path);
                const std::string got = v ? valueText(*v) : std::string("<missing>");
                const bool good = got == want;
                ok = ok && good;
                checks += " " + path + "=" + got + (good ? "" : " (want " + want + ")");
            }
            std::printf("RECIPE %s %d -> exit %d%s%s %s\n", r.family.c_str(), l.number, p.exit, code.empty() ? "" : (" " + code).c_str(), checks.c_str(),
                        ok ? "ok" : "FAILED");
            t << r.family << " " << l.number << " -> exit " << p.exit << (code.empty() ? "" : " " + code) << checks << (ok ? " ok" : " FAILED") << "\n";
            if (!ok) {
                ++failures;
                std::printf("FAIL %s line %d: want exit %d: %s\n%s\n", r.family.c_str(), l.number, l.exit, l.text.c_str(), p.out.substr(0, 600).c_str());
                break;  // later lines depend on this one
            }
        }
    }
    writeFile(transcriptFile, t.str());
    if (failures || recipes.size() != kFamilies.size()) {
        std::printf("r6_cli_docs_check: FAILED cookbook (%d failing recipes, %zu recipes)\n", failures, recipes.size());
        return 1;
    }
    std::printf("r6_cli_docs_check: OK cookbook recipes=%zu lines=%d\n", recipes.size(), total);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_cli_docs_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        if (mode == "docs" && argc == 3) return modeDocs(mg::pathFromUtf8(argv[2]));
        if (mode == "cookbook" && argc == 6) {
            std::error_code ec;
            const fs::path work = mg::pathFromUtf8(argv[4]);
            fs::remove_all(work, ec);
            fs::create_directories(work, ec);
            return modeCookbook(argv[2], mg::pathFromUtf8(argv[3]), work, mg::pathFromUtf8(argv[5]));
        }
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    std::printf("usage: r6_cli_docs_check docs <root> | cookbook <midigenesis_ws|none> <root> <work> <transcript>\n");
    return 2;
}
