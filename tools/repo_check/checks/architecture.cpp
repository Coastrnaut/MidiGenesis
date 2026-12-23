// architecture (CTest governance.architecture, governance.architecture_negative): MG-143 architecture checker. Port of
// scripts/arch_check.py (MG-848) with the same rules, messages and counts; the negative cases are those of the
// former tests/scripts/test_arch_check.py.
//   mg_repo_check architecture [--root DIR] [--self-test] [--plant DIR] [--indirect]
// Checks actual `#include` directives (comments and string literals ignored) and `target_link_libraries` edges in
// every CMakeLists.txt against docs/architecture/dependency-rules.json, with link rules applied transitively over
// project targets, plus MG-482 construct rules (forbidden constructions such as provider adapters outside the factory,
// matched on stripped code lines outside the allowed files), and validates the ADRs the rules cite.
// MG-2005: include rules also follow helper files outside the layer (`ARCH <rule> <file>:<line> <include> through
// <helper>[ -> <helper>]:<line>`); what an approved include brings in is printed as `NOTE`, never hidden and never a
// failure. `--indirect` (CTest governance.architecture_indirect) runs the planted indirect cases, then the repository.
// Exit 0 clean, 1 violations (`ARCH <rule> <location> <dependency>` / `ADR <file> <problem>`), 2 IO/rules error.
#include <deque>
#include <iostream>
#include <map>
#include <regex>
#include <set>

#include "checks/decisions_page.h"
#include "checks/gov_text.h"

namespace mg::repo_check {
namespace {

using py::Value;

const std::set<std::string> kSrcSuffixes = {".cpp", ".h", ".hpp", ".cc", ".cxx", ".inl"};
const char* const kAdrSections[] = {"\n### Status\n", "\n### Context\n", "\n### Decision\n", "\n### Consequences\n",
                                    "\n### Rules\n"};
constexpr const char* kRules = "docs/architecture/dependency-rules.json";

const std::regex& includeRe() {
    static const std::regex re(R"re(^\s*#\s*include\s*[<"]([^>"]+)[>"])re");
    return re;
}

// Lines with comments and string literals removed (preprocessor lines keep their include target).
std::vector<std::string> stripCode(const std::string& text) {
    std::vector<std::string> out;
    bool inBlock = false;
    for (const auto& line : splitLines(text)) {
        std::string res;
        std::size_t i = 0;
        while (i < line.size()) {
            if (inBlock) {
                const auto j = line.find("*/", i);
                if (j == std::string::npos) {
                    i = line.size();
                    continue;
                }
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
            if (ch == '"' && !std::regex_search(res + line.substr(i), includeRe())) {
                std::size_t j = i + 1;
                while (j < line.size() && line[j] != '"') j += line[j] == '\\' ? 2 : 1;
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

std::string str(const Value* v) { return v ? py::str(*v) : std::string("None"); }
std::vector<Value> list(const Value* v) { return v && v->isArr() ? v->items() : std::vector<Value>{}; }
std::vector<Value> list(const Value& o, std::string_view k) { return list(o.isObj() ? o.find(k) : nullptr); }

bool isRepoSkipped(const std::string& rel) {
    return rel.rfind("build/", 0) == 0 || rel.rfind(".claude/", 0) == 0 || rel.rfind("out/", 0) == 0;
}

using Edges = std::map<std::string, std::vector<std::string>>;

// The items named by one link token: the token, or what a generator expression yields under any condition
// (`$<LINK_ONLY:a>`, `$<$<PLATFORM_ID:Windows>:a>`): the text after the last single colon, without the closing brackets.
std::vector<std::string> linkItems(const std::string& token) {
    if (token.rfind("$<", 0) != 0) return {token};
    std::size_t from = 2;
    for (std::size_t i = 2; i < token.size(); ++i) {
        if (token[i] != ':') continue;
        if (i + 1 < token.size() && token[i + 1] == ':') {
            ++i;  // "::" belongs to a target name
            continue;
        }
        from = i + 1;
    }
    std::vector<std::string> out;
    std::string item;
    for (std::size_t i = from; i <= token.size(); ++i) {
        const char ch = i < token.size() ? token[i] : ';';
        if (ch == ';' || ch == ',' || ch == '>') {
            if (!item.empty()) out.push_back(item);
            item.clear();
        } else {
            item += ch;
        }
    }
    return out;
}

// aliases: `add_library(<name> ALIAS <target>)`, a second name of the target.
Edges linkEdges(const Context& ctx, std::map<std::string, std::string>& aliases) {
    Edges edges;
    static const std::regex aliasRe(R"(add_library\s*\(\s*([^\s)]+)\s+ALIAS\s+([^\s)]+)\s*\))");
    static const std::regex comment("#[^\\n]*");
    static const std::regex tll(R"(target_link_libraries\s*\(([^)]*)\))");
    std::vector<std::string> rels;
    for (const auto& r : listFiles(ctx.root, ctx.files)) {
        const auto slash = r.rfind('/');
        if ((slash == std::string::npos ? r : r.substr(slash + 1)) == "CMakeLists.txt") rels.push_back(r);
    }
    std::sort(rels.begin(), rels.end(), gov::pyPathLess);
    for (const auto& rel : rels) {
        if (isRepoSkipped(rel)) continue;
        const std::string text = std::regex_replace(gov::readUniversal(ctx.root / pathFromUtf8(rel)), comment, "");
        for (std::sregex_iterator it(text.begin(), text.end(), tll), end; it != end; ++it) {
            const auto toks = py::split((*it)[1].str());
            if (toks.empty()) continue;
            auto& deps = edges[toks[0]];
            for (std::size_t i = 1; i < toks.size(); ++i) {
                const auto& t = toks[i];
                if (t == "PUBLIC" || t == "PRIVATE" || t == "INTERFACE") continue;
                for (auto& item : linkItems(t)) deps.push_back(std::move(item));
            }
        }
        for (std::sregex_iterator it(text.begin(), text.end(), aliasRe), end; it != end; ++it)
            aliases[(*it)[1].str()] = (*it)[2].str();
    }
    return edges;
}

std::vector<std::string> closure(const Edges& edges, const std::map<std::string, std::string>& aliases,
                                 const std::string& start) {
    std::set<std::string> seen;
    std::deque<std::string> stack;
    std::vector<std::string> order;
    if (const auto it = edges.find(start); it != edges.end()) stack.assign(it->second.begin(), it->second.end());
    while (!stack.empty()) {
        const std::string d = stack.front();
        stack.pop_front();
        if (!seen.insert(d).second) continue;
        order.push_back(d);
        if (const auto a = aliases.find(d); a != aliases.end()) stack.push_back(a->second);
        if (const auto it = edges.find(d); it != edges.end()) stack.insert(stack.end(), it->second.begin(), it->second.end());
    }
    return order;
}

// ---- MG-2005: includes reached through files outside the layer ----

struct Include {
    std::size_t line = 0;  // from 1
    std::string name;
    std::vector<std::string> files;  // the repository files it can mean; empty for system and library headers
};

class IncludeGraph {
public:
    using LinesOf = std::function<const std::vector<std::string>&(const fs::path&)>;
    IncludeGraph(const fs::path& root, LinesOf linesOf) : root_(root), linesOf_(std::move(linesOf)) {
        for (const char* base : {"include", "src"})
            for (const auto& f : gov::rglobFiles(root / base)) {
                const std::string rel = relPosix(root, f);
                byName_[rel.substr(rel.rfind('/') + 1)].push_back(rel);
            }
    }

    const std::vector<Include>& of(const std::string& rel) {
        if (const auto it = cache_.find(rel); it != cache_.end()) return it->second;
        std::vector<Include> out;
        const auto& lines = linesOf_(root_ / pathFromUtf8(rel));
        for (std::size_t n = 0; n < lines.size(); ++n) {
            std::smatch m;
            if (!std::regex_search(lines[n], m, includeRe())) continue;
            const bool quoted = m[0].str().find('"') != std::string::npos;
            out.push_back({n + 1, m[1].str(), resolve(rel, m[1].str(), quoted)});
        }
        return cache_.emplace(rel, std::move(out)).first->second;
    }

private:
    // As the compiler looks: the folder of the including file, include/, src/. A few targets add folders of their own;
    // then every file whose path ends in the name counts, so none is missed.
    std::vector<std::string> resolve(const std::string& from, const std::string& name, bool quoted) const {
        const auto slash = from.rfind('/');
        std::vector<std::string> bases;
        if (quoted) bases.push_back(slash == std::string::npos ? "" : from.substr(0, slash + 1));
        bases.insert(bases.end(), {"include/", "src/"});
        for (const auto& base : bases) {
            const std::string rel = utf8(pathFromUtf8(base + name).lexically_normal());
            std::error_code ec;
            if (rel.rfind("..", 0) != 0 && fs::is_regular_file(root_ / pathFromUtf8(rel), ec)) return {rel};
        }
        std::vector<std::string> out;
        if (!quoted && name.find('/') == std::string::npos) return out;
        const std::string tail = "/" + utf8(pathFromUtf8(name).lexically_normal());
        if (const auto it = byName_.find(tail.substr(tail.rfind('/') + 1)); it != byName_.end())
            for (const auto& rel : it->second)
                if (rel.size() > tail.size() && rel.compare(rel.size() - tail.size(), tail.size(), tail) == 0) out.push_back(rel);
        return out;
    }

    fs::path root_;
    LinesOf linesOf_;
    std::map<std::string, std::vector<std::string>> byName_;
    std::map<std::string, std::vector<Include>> cache_;
};

// One rule: a breadth-first walk from the layer's files (in their listed order), so each helper is reached by its
// shortest chain. Files of the layer are only starting points: their own includes are judged directly.
class IndirectWalk {
public:
    IndirectWalk(IncludeGraph& graph, std::string id, const std::vector<std::regex>& forbid, const std::set<std::string>& layer)
        : graph_(graph), id_(std::move(id)), forbid_(forbid), layer_(layer) {}

    // allowed: per file the approved headers. Appends findings to problems and approved-include chains to notes.
    void run(const std::vector<std::string>& starts, const std::map<std::string, std::set<std::string>>& allowed,
             std::vector<std::string>& problems, std::vector<std::string>& notes) {
        std::vector<Node> plain, approved;
        for (const auto& f : starts) {
            const auto a = allowed.find(f);
            for (const auto& inc : graph_.of(f)) {
                const bool ok = a != allowed.end() && a->second.count(inc.name);
                if (!ok && forbidden(inc.name)) continue;  // reported directly
                for (const auto& to : inc.files)
                    (ok ? approved : plain).push_back({to, -1, f + ":" + std::to_string(inc.line), ok ? inc.name : ""});
            }
        }
        std::set<std::string> reported;
        walk(std::move(plain), false, reported, problems);
        walk(std::move(approved), true, reported, notes);
    }

private:
    struct Node {
        std::string file;
        int parent = -1;
        std::string entry, approvedBy;
    };

    bool forbidden(const std::string& inc) const {
        return std::any_of(forbid_.begin(), forbid_.end(), [&](const std::regex& p) { return std::regex_search(inc, p); });
    }

    void walk(std::vector<Node> queue, bool note, std::set<std::string>& reported, std::vector<std::string>& out) {
        std::set<std::string> seen;
        std::vector<Node> nodes;  // visited, for the chain
        std::size_t next = 0;
        while (next < queue.size()) {
            const Node node = queue[next++];
            if (layer_.count(node.file) || !seen.insert(node.file).second) continue;
            nodes.push_back(node);
            const int self = static_cast<int>(nodes.size()) - 1;
            for (const auto& inc : graph_.of(node.file)) {
                const bool bad = forbidden(inc.name);
                if (bad && reported.insert(node.file + ":" + std::to_string(inc.line)).second)
                    out.push_back((note ? "NOTE " : "ARCH ") + id_ + " " + node.entry + " " + inc.name + " through " +
                                  chain(nodes, self) + ":" + std::to_string(inc.line) +
                                  (note ? " (approved include " + node.approvedBy + ")" : ""));
                if (bad && !note) continue;  // the finding names it; what it includes adds nothing
                for (const auto& to : inc.files) queue.push_back({to, self, node.entry, node.approvedBy});
            }
        }
    }

    static std::string chain(const std::vector<Node>& nodes, int at) {
        std::string out = nodes[static_cast<std::size_t>(at)].file;
        for (int i = nodes[static_cast<std::size_t>(at)].parent; i >= 0; i = nodes[static_cast<std::size_t>(i)].parent)
            out = nodes[static_cast<std::size_t>(i)].file + " -> " + out;
        return out;
    }

    IncludeGraph& graph_;
    std::string id_;
    const std::vector<std::regex>& forbid_;
    const std::set<std::string>& layer_;
};

std::vector<std::regex> compile(const std::vector<Value>& pats) {
    std::vector<std::regex> out;
    for (const auto& p : pats) out.emplace_back(py::str(p));
    return out;
}

std::size_t checkAdrs(const fs::path& root, const Value& rules, std::vector<std::string>& problems) {
    const auto page = decisions::read(gov::readUniversal(root / pathFromUtf8(decisions::kPage)));
    const auto& adrs = page.records;
    if (!page.partFound) problems.push_back("ADR " + folded::missingPart(decisions::kPage, decisions::kPart));
    if (adrs.empty()) problems.push_back(std::string("ADR ") + decisions::kPage + " has no decisions");
    for (const auto& name : page.doubled) problems.push_back("ADR " + name + " stands twice in " + decisions::kPage);
    if (page.headings != static_cast<int>(adrs.size()))
        problems.push_back(std::string("ADR ") + decisions::kPage + " has " + std::to_string(page.headings) +
                           " headings '## ADR' and " + std::to_string(adrs.size()) + " decision marks");
    std::vector<Value> all = list(rules, "include_rules");
    for (const char* k : {"link_rules", "construct_rules"})
        for (auto& r : list(rules, k)) all.push_back(r);
    static const std::regex listed(R"((?:^|\n)-[ \t\f\v]+([a-z0-9-]+)[ \t\f\v]*(?=\n|$))");
    for (const auto& [stem, text] : adrs) {
        for (const char* sec : kAdrSections)
            if (text.find(sec) == std::string::npos) {
                const std::string name = sec;
                problems.push_back("ADR " + stem + " missing section '" + name.substr(1, name.size() - 2) + "'");
            }
        std::string status;
        if (const auto s = text.find("\n### Status\n"); s != std::string::npos) {
            status = text.substr(s + 12);
            if (const auto e = status.find("\n### "); e != std::string::npos) status = status.substr(0, e);
        }
        if (status.find("Accepted") == std::string::npos) problems.push_back("ADR " + stem + " status is not Accepted");
        std::set<std::string> ids;
        if (const auto s = text.find("\n### Rules\n"); s != std::string::npos) {
            const std::string tail = text.substr(s + 10);
            for (std::sregex_iterator it(tail.begin(), tail.end(), listed), end; it != end; ++it) ids.insert((*it)[1].str());
        }
        for (const auto& r : all) {
            const Value* adr = r.find("adr");
            if (adr && adr->isStr() && adr->str() == stem && !ids.count(str(r.find("id"))))
                problems.push_back("ADR " + stem + " does not list rule " + str(r.find("id")));
        }
    }
    for (const auto& r : all) {
        const Value* adr = r.find("adr");
        if (!(adr && adr->isStr() && adrs.count(adr->str())))
            problems.push_back("ARCH " + str(r.find("id")) + " rules-file cites missing ADR " + str(adr));
    }
    return adrs.size();
}

// "allow_one" of a construct rule (MG-4036): the file holds what the rule finds exactly once and only in the given form.
// Any other hit, a second one and a missing one are problems.
void checkOne(const std::string& id, const std::string& rel, const std::vector<std::string>& lines, const std::vector<std::regex>& pats,
              const std::string& form, std::vector<std::string>& problems) {
    bool found = false;
    for (std::size_t n = 0; n < lines.size(); ++n)
        for (const auto& p : pats)
            for (std::sregex_iterator m(lines[n].begin(), lines[n].end(), p), end; m != end; ++m) {
                const std::string upTo = lines[n].substr(0, static_cast<std::size_t>(m->position() + m->length()));
                const bool inForm = upTo.size() >= form.size() && upTo.compare(upTo.size() - form.size(), form.size(), form) == 0;
                if (inForm && !found) found = true;
                else problems.push_back("ARCH " + id + " " + rel + ":" + std::to_string(n + 1) + " " + py::strip(m->str()) +
                                        " (this file may hold one " + form + "...) and nothing else)");
            }
    if (!found) problems.push_back("ARCH " + id + " " + rel + " expected one " + form + "...)");
}

int runCheck(const Context& ctx) {
    const fs::path& root = ctx.root;
    const auto text = py::readText(root / pathFromUtf8(kRules));
    std::string err;
    std::optional<Value> rules;
    if (text) rules = py::loads(*text, &err);
    else err = "[Errno 2] No such file or directory: '" + utf8(root / pathFromUtf8(kRules)) + "'";
    if (!rules) {
        std::cout << "cannot read rules: " << err << "\n";
        return kExitError;
    }
    std::vector<std::string> problems, notes;
    std::size_t files = 0;
    std::map<std::string, std::vector<std::string>> stripped;
    std::map<std::string, std::vector<fs::path>> dirFiles;
    const auto filesOf = [&](const fs::path& d) -> const std::vector<fs::path>& {
        const std::string key = utf8(d);
        auto it = dirFiles.find(key);
        if (it == dirFiles.end()) it = dirFiles.emplace(key, gov::rglobFiles(d)).first;
        return it->second;
    };
    const auto linesOf = [&](const fs::path& f) -> const std::vector<std::string>& {
        const std::string key = utf8(f);
        auto it = stripped.find(key);
        if (it == stripped.end()) it = stripped.emplace(key, stripCode(gov::readUniversal(f))).first;
        return it->second;
    };
    try {
        const Value& layers = (*rules)["layers"];
        IncludeGraph graph(root, linesOf);
        for (const auto& rule : list(*rules, "include_rules")) {
            const auto pats = compile(list(rule, "forbid"));
            const std::string id = str(rule.find("id"));
            std::vector<std::string> starts;
            std::map<std::string, std::set<std::string>> allowedOf;
            for (const auto& base : list(layers[py::str(rule["layer"])], "paths")) {
                const fs::path d = root / pathFromUtf8(py::str(base));
                std::error_code ec;
                if (!fs::is_directory(d, ec)) continue;  // future module: rule inert until it exists
                for (const auto& f : filesOf(d)) {
                    if (!kSrcSuffixes.count(gov::lowerAscii(gov::suffix(f)))) continue;
                    ++files;
                    const auto& lines = linesOf(f);
                    // MG-1196: "allow_includes" names one file and the exact headers it may include despite the rule.
                    const Value* allowMap = rule.find("allow_includes");
                    std::set<std::string> allowed;
                    if (allowMap)
                        for (const auto& a : list(*allowMap, relPosix(root, f))) allowed.insert(py::str(a));
                    starts.push_back(relPosix(root, f));
                    if (!allowed.empty()) allowedOf[starts.back()] = allowed;
                    for (std::size_t n = 0; n < lines.size(); ++n) {
                        std::smatch m;
                        if (!std::regex_search(lines[n], m, includeRe())) continue;
                        const std::string inc = m[1].str();
                        if (allowed.count(inc)) continue;
                        if (std::any_of(pats.begin(), pats.end(), [&](const std::regex& p) { return std::regex_search(inc, p); }))
                            problems.push_back("ARCH " + id + " " + relPosix(root, f) + ":" + std::to_string(n + 1) + " " + inc);
                    }
                }
            }
            const std::set<std::string> layerFiles(starts.begin(), starts.end());
            IndirectWalk(graph, id, pats, layerFiles).run(starts, allowedOf, problems, notes);
        }
        std::map<std::string, std::string> aliases;
        const Edges edges = linkEdges(ctx, aliases);
        for (const auto& rule : list(*rules, "link_rules")) {
            const auto pats = compile(list(rule, "forbid"));
            const Value* tr = rule.find("transitive");
            for (const auto& t : list(rule, "targets")) {
                const std::string tgt = py::str(t);
                const auto it = edges.find(tgt);
                if (it == edges.end()) continue;  // target not defined (yet)
                const auto deps = tr && tr->truthy() ? closure(edges, aliases, tgt) : it->second;
                for (const auto& dep : deps)
                    if (std::any_of(pats.begin(), pats.end(), [&](const std::regex& p) { return std::regex_search(dep, p); }))
                        problems.push_back("ARCH " + str(rule.find("id")) + " target:" + tgt + " " + dep);
            }
        }
        for (const auto& rule : list(*rules, "construct_rules")) {
            const auto pats = compile(list(rule, "patterns"));
            std::set<std::string> allow;
            for (const auto& a : list(rule, "allow")) allow.insert(py::str(a));
            const Value* one = rule.find("allow_one");  // file -> the one form that may stand there, exactly once
            const Value* sp = rule.find("skip_preprocessor");
            const bool skipPre = sp && sp->truthy();
            for (const auto& base : list(rule, "paths")) {
                const fs::path d = root / pathFromUtf8(py::str(base));
                std::error_code ec;
                if (!fs::is_directory(d, ec)) continue;
                for (const auto& f : filesOf(d)) {
                    if (!kSrcSuffixes.count(gov::lowerAscii(gov::suffix(f)))) continue;
                    const std::string rel = relPosix(root, f);
                    if (allow.count(rel) || isRepoSkipped(rel)) continue;
                    ++files;
                    const auto& lines = linesOf(f);
                    if (const Value* form = one ? one->find(rel) : nullptr) {
                        checkOne(str(rule.find("id")), rel, lines, pats, py::str(*form), problems);
                        continue;
                    }
                    for (std::size_t n = 0; n < lines.size(); ++n) {
                        if (skipPre && py::strip(lines[n]).rfind('#', 0) == 0) continue;
                        for (const auto& p : pats) {
                            std::smatch m;
                            if (std::regex_search(lines[n], m, p)) {
                                problems.push_back("ARCH " + str(rule.find("id")) + " " + rel + ":" + std::to_string(n + 1) +
                                                   " " + py::strip(m[0].str()));
                                break;
                            }
                        }
                    }
                }
            }
        }
        const std::size_t nadrs = checkAdrs(root, *rules, problems);
        for (const auto& p : problems) std::cout << p << "\n";
        for (const auto& note : notes) std::cout << note << "\n";
        const std::size_t nrules =
            list(*rules, "include_rules").size() + list(*rules, "link_rules").size() + list(*rules, "construct_rules").size();
        if (!problems.empty()) {
            std::cout << problems.size() << " architecture problem(s)\n";
            return kExitDefects;
        }
        std::cout << "architecture clean (" << files << " source files, " << nrules << " rules, " << nadrs << " ADRs, "
                  << edges.size() << " linked targets)\n";
        return kExitOk;
    } catch (const std::exception& e) {
        std::cout << "cannot read rules: " << e.what() << "\n";
        return kExitError;
    }
}

// ---- planted cases (the former tests/scripts/test_arch_check.py) ----

const char* const kBaseSrc =
    "add_library(mg_core STATIC ${SOURCES})\ntarget_link_libraries(midigenesis PRIVATE mg_core)\n";

using Edit = std::function<void(const fs::path&)>;

void setUp(const fs::path& d, const fs::path& repo) {
    gov::copyFile(repo / pathFromUtf8(kRules), d / pathFromUtf8(kRules));
    gov::copyFile(repo / pathFromUtf8(decisions::kPage), d / pathFromUtf8(decisions::kPage));
    gov::writeFile(d, "src/CMakeLists.txt", kBaseSrc);
    gov::writeFile(d, "src/qt/CMakeLists.txt", "target_link_libraries(mg_qtsupport PUBLIC mg_core Qt6::Core Qt6::Network)\n");
    gov::writeFile(d, "src/gui/CMakeLists.txt",
                   "target_link_libraries(mg_gui PUBLIC mg_qtsupport Qt6::Widgets Qt6::Gui)\n"
                   "target_link_libraries(midigenesis_studio PRIVATE mg_gui)\n");
    gov::writeFile(d, "src/core/ok.cpp", "#include <vector>\n#include \"midigenesis/core/score.h\"\n");
    gov::writeFile(d, "src/qt/ok.cpp", "#include <QString>\n#include <QNetworkAccessManager>\n");
}

gov::Plant plant(std::string name, int want, std::vector<std::string> needles, Edit edit) {
    return {std::move(name),
            [edit](const fs::path& d, const fs::path& repo) {
                setUp(d, repo);
                if (edit) edit(d);
            },
            want, std::move(needles)};
}

Edit writes(std::vector<std::pair<std::string, std::string>> files) {
    return [files](const fs::path& d) {
        for (const auto& [rel, text] : files) gov::writeFile(d, rel, text);
    };
}

void replaceIn(const fs::path& p, std::string_view from, std::string_view to) {
    py::writeText(p, py::replaceAll(gov::readUniversal(p), from, to));
}

std::vector<gov::Plant> plants() {
    using P = std::vector<std::string>;
    std::vector<gov::Plant> p;
    p.push_back(plant("clean_tree_passes", 0, P{"architecture clean"}, nullptr));
    p.push_back(plant("core_includes_qt", 1, P{"src/core/x.cpp", "QString"}, writes({{"src/core/x.cpp", "#include <QString>\n"}})));
    p.push_back(plant("core_includes_network", 1, P{"src/generators/y.cpp", "winsock2.h"},
                      writes({{"src/generators/y.cpp", "#include <winsock2.h>\n"}})));
    p.push_back(plant("core_includes_service_header", 1, P{"src/mgl/z.cpp", "midigenesis/qt/llm.h"},
                      writes({{"src/mgl/z.cpp", "#include \"midigenesis/qt/llm.h\"\n"}})));
    p.push_back(plant("cli_links_qt", 1, P{"midigenesis", "Qt6::Core"},
                      writes({{"src/CMakeLists.txt", "target_link_libraries(midigenesis PRIVATE mg_core Qt6::Core)\n"}})));
    p.push_back(plant("core_links_qt", 1, P{"mg_core", "Qt6::Gui"},
                      writes({{"src/CMakeLists.txt",
                               "target_link_libraries(mg_core PUBLIC Qt6::Gui)\ntarget_link_libraries(midigenesis PRIVATE mg_core)\n"}})));
    p.push_back(plant("toolservice_links_gui", 1, P{"midigenesis_mcp", "mg_gui"},
                      writes({{"src/mcp/CMakeLists.txt", "target_link_libraries(midigenesis_mcp PRIVATE mg_core mg_gui)\n"}})));
    p.push_back(plant("cli_links_gui_transitively", 1, P{"midigenesis", "mg_gui"},
                      writes({{"src/CMakeLists.txt", "target_link_libraries(\n    midigenesis\n    PRIVATE mg_gui)\n"}})));
    p.push_back(plant("service_includes_studio_header", 1, P{"src/qt/bad.cpp", "midigenesis/gui/panels.h"},
                      writes({{"src/qt/bad.cpp", "#include \"../gui/mainwindow.h\"\n#include \"midigenesis/gui/panels.h\"\n"}})));
    p.push_back(plant("commented_include_ignored", 0, P{},
                      writes({{"src/core/c.cpp",
                               "// #include <QString>\n/* #include <winsock2.h> */\nconst char* s = \"#include <QWidget>\";\n"}})));
    p.push_back(plant("adapter_declaration_outside_factory", 1, P{"provider-adapter-factory-only", "src/gui/x.cpp:1"},
                      writes({{"src/gui/x.cpp", "void f(){ qt::ClaudeMessagesProvider claude(cfg); }\n"}})));
    p.push_back(plant("adapter_temporary_outside_factory", 1, P{"provider-adapter-factory-only", "src/qt/y.cpp:1"},
                      writes({{"src/qt/y.cpp", "bool b = OpenAiCompatibleProvider(c).capabilities().requiresConsent;\n"}})));
    p.push_back(plant("adapter_new_and_make_shared", 1, P{"src/gui/z.cpp:1", "src/gui/z.cpp:2", "src/gui/z.cpp:3"},
                      writes({{"src/gui/z.cpp", "auto* p = new mg::qt::OpenAiCompatibleProvider(cfg);\n"
                                                "auto s = std::make_shared<qt::ClaudeMessagesProvider>(cfg);\n"
                                                "auto u = std::make_unique< OpenAiCompatibleProvider >(cfg);\n"}})));
    p.push_back(plant("adapter_in_dev_tool", 1, P{"provider-adapter-factory-only", "tests/tools/tool_lib.cpp:1"},
                      writes({{"tests/tools/tool_lib.cpp", "mg::qt::OpenAiCompatibleProvider http{llmCfg};\n"}})));
    p.push_back(plant("adapter_allowed_in_factory_and_comments", 0, P{},
                      writes({{"src/qt/provider_factory.cpp", "auto p = std::make_unique<ClaudeMessagesProvider>(cfg);\n"},
                              {"src/gui/doc.cpp", "// ClaudeMessagesProvider claude(cfg);\nconst char* s = \"new OpenAiCompatibleProvider(c)\";\n"
                                                  "void g(qt::ClaudeMessagesProvider* p, const OpenAiCompatibleProvider& q);\n"}})));
    p.push_back(plant("network_object_outside_transport", 1, P{"network-objects-transport-only", "src/gui/net.cpp:2"},
                      writes({{"src/gui/net.cpp", "#include <QNetworkAccessManager>\nvoid h(){ QNetworkAccessManager nam; }\n"}})));
    p.push_back(plant("network_object_type_checks_are_not_constructions", 0, P{},
                      writes({{"tests/tools/scan.cpp", "bool none = w.findChildren<QNetworkAccessManager*>().isEmpty();\n"
                                                       "void k(QNetworkReply* reply, const QNetworkRequest& rq);\n"}})));
    p.push_back(plant("network_object_new_and_temporary", 1, P{"src/gui/net2.cpp:1", "src/gui/net2.cpp:2"},
                      writes({{"src/gui/net2.cpp", "auto* m = new QNetworkAccessManager(this);\nauto r = QNetworkRequest(QUrl(u));\n"}})));
    p.push_back(plant("network_object_allowed_in_transport", 0, P{},
                      writes({{"src/qt/llm.cpp", "void t(){ QNetworkAccessManager nam; QNetworkRequest rq; }\n"}})));
    p.push_back(plant("consent_grant_outside_user_sites", 1,
                      P{"consent-grant-user-sites-only", "src/orchestration/resume.cpp:1", "src/qt/auto.cpp:1"},
                      writes({{"src/orchestration/resume.cpp", "void r(Store& s){ s.grant(req, ConsentScope::Session); }\n"},
                              {"src/qt/auto.cpp", "void a(Store* s){ s->grant(req, ConsentScope::Persistent); }\n"}})));
    p.push_back(plant("consent_grant_allowed_at_prompt_sites", 0, P{},
                      writes({{"src/gui/consentdialog.cpp", "void g(Store& s){ s.grant(req, scope); }\n"},
                              {"src/gui/mainwindow.cpp", "void g(){ consent_->grant(request, scope); }\n"},
                              {"src/gui/x.cpp", "// store.grant(r, s) only in comments\nbool granted = true;\n"}})));
    // MG-4036: two files may hold one grant of the right to send an imported song, and no other grant.
    const std::string right = "void y(){ ai::sendrights::rightsBook().grant(material, route, at); }\n";
    p.push_back(plant("consent_one_send_right_passes", 0, P{},
                      writes({{"src/gui/context_action_dialog.cpp", right}, {"src/cli/studio/studio_critique.cpp", right}})));
    p.push_back(plant("consent_second_send_right", 1, P{"consent-grant-user-sites-only", "src/gui/context_action_dialog.cpp:2"},
                      writes({{"src/gui/context_action_dialog.cpp", right + right}})));
    p.push_back(plant("consent_second_send_right_on_one_line", 1, P{"consent-grant-user-sites-only", "src/cli/studio/studio_critique.cpp:1"},
                      writes({{"src/cli/studio/studio_critique.cpp",
                               "void y(){ ai::sendrights::rightsBook().grant(m, r, at); ai::sendrights::rightsBook().grant(n, r, at); }\n"}})));
    p.push_back(plant("consent_other_grant_in_send_right_file", 1, P{"consent-grant-user-sites-only", "src/gui/context_action_dialog.cpp:2"},
                      writes({{"src/gui/context_action_dialog.cpp", right + "void g(){ consent_->grant(request, scope); }\n"}})));
    p.push_back(plant("consent_other_grant_instead_of_send_right", 1, P{"consent-grant-user-sites-only", "src/cli/studio/studio_critique.cpp:1"},
                      writes({{"src/cli/studio/studio_critique.cpp", "void g(Store& s){ s.grant(req, scope); }\n"}})));
    p.push_back(plant("consent_send_right_gone", 1, P{"consent-grant-user-sites-only", "src/cli/studio/studio_critique.cpp", "expected one"},
                      writes({{"src/cli/studio/studio_critique.cpp", "void g(){}\n"}})));
    p.push_back(plant("construct_rule_must_be_listed_in_adr", 1,
                      P{"ADR 0007-unified-provider-factory", "network-objects-transport-only"}, [](const fs::path& d) {
                          replaceIn(d / pathFromUtf8(decisions::kPage),
                                    "- network-objects-transport-only", "");
                      }));
    p.push_back(plant("adr_must_be_accepted", 1, P{"ADR 0001-qt-free-network-free-core status is not Accepted"}, [](const fs::path& d) {
        replaceIn(d / pathFromUtf8(decisions::kPage), "Accepted (2026-11-30, MG-143)", "Proposed");
    }));
    p.push_back(plant("decision_without_mark", 1, P{"9 headings", "8 decision marks"}, [](const fs::path& d) {
        replaceIn(d / pathFromUtf8(decisions::kPage), decisions::kPart, std::string(decisions::kPart) + "\n\n### ADR 0009: no mark\n");
    }));
    p.push_back(plant("decisions_page_empty", 1, P{"README.md has no decisions"},
                      [](const fs::path& d) { gov::writeFile(d, decisions::kPage, ""); }));
    // owner decision 97 (wave 1 review M1): a renamed folded heading is a named defect, never the whole page
    p.push_back(plant("decisions_part_renamed", 1, P{"FOLDED-PART-MISSING docs/architecture/README.md", "has no decisions"},
                      [](const fs::path& d) {
                          replaceIn(d / pathFromUtf8(decisions::kPage), decisions::kPart, "## Reference: Decisions (renamed)");
                      }));
    p.push_back(plant("decision_mark_twice", 1, P{"0002-mgl-in-core stands twice"}, [](const fs::path& d) {
        replaceIn(d / pathFromUtf8(decisions::kPage), decisions::kPart,
                  std::string(decisions::kPart) + "\n\n<!-- decision: 0002-mgl-in-core -->\n### ADR 0002: again\n");
    }));
    p.push_back(plant("rule_must_cite_existing_adr", 1, P{"9999-missing"}, [](const fs::path& d) {
        replaceIn(d / pathFromUtf8(kRules), "0005-mcp-tool-service-process", "9999-missing");
    }));
    p.push_back(plant("workspace_core_includes_qt", 1, P{"core-no-qt", "src/workspace/w.cpp"},
                      writes({{"src/workspace/w.cpp", "#include <QString>\n"}})));
    p.push_back(plant("pianoroll_and_timeline_are_core", 1, P{"src/pianoroll/p.cpp", "src/timeline/t.cpp"},
                      writes({{"src/pianoroll/p.cpp", "#include <QPainter>\n"},
                              {"src/timeline/t.cpp", "#include \"midigenesis/gui/panels.h\"\n"}})));
    p.push_back(plant("shell_is_core", 1, P{"core-no-qt", "src/shell/s.cpp"}, writes({{"src/shell/s.cpp", "#include <QWidget>\n"}})));
    p.push_back(plant("studio_cli_links_storage_transitively", 1,
                      P{"studio-cli-links-core-mcp-only target:mg_studio_cli mg_ws_cli",
                        "studio-cli-links-core-mcp-only target:midigenesis_studio_core mg_workspace_qt"},
                      writes({{"src/CMakeLists.txt", std::string(kBaseSrc) +
                                                         "target_link_libraries(mg_studio_cli PUBLIC mg_core mg_mcp mg_ws_cli)\n"
                                                         "target_link_libraries(mg_ws_cli PUBLIC mg_core mg_workspace_qt)\n"
                                                         "target_link_libraries(midigenesis_studio_core PRIVATE mg_studio_cli mg_core)\n"}})));
    p.push_back(plant("studio_cli_core_and_mcp_links_pass", 0, P{},
                      writes({{"src/CMakeLists.txt", std::string(kBaseSrc) +
                                                         "target_link_libraries(mg_studio_cli PUBLIC mg_core mg_mcp)\n"
                                                         "target_link_libraries(midigenesis_studio_core PRIVATE mg_studio_cli mg_core)\n"}})));
    p.push_back(plant("visualhost_links_studio", 1, P{"visualhost-links-no-studio", "mg_gui"},
                      writes({{"src/visualhost/CMakeLists.txt",
                               "target_link_libraries(midigenesis_visualhost PRIVATE mg_qtsupport Qt6::Gui mg_gui)\n"}})));
    p.push_back(plant("visualhost_service_and_gui_links_pass", 0, P{},
                      writes({{"src/visualhost/CMakeLists.txt",
                               "target_link_libraries(midigenesis_visualhost PRIVATE mg_qtsupport Qt6::Gui)\n"},
                              {"src/visualhost/main.cpp",
                               "#include <QGuiApplication>\n#include \"midigenesis/qt/projectm_library.h\"\n"}})));
    p.push_back(plant("visualhost_includes_widgets", 1, P{"visualhost-no-studio", "src/visualhost/main.cpp"},
                      writes({{"src/visualhost/main.cpp", "#include <QWidget>\n"}})));
    p.push_back(plant("storage_includes_widgets", 1, P{"storage-no-gui-network", "src/workspace_qt/s.cpp"},
                      writes({{"src/workspace_qt/s.cpp", "#include <QWidget>\n"}})));
    p.push_back(plant("storage_includes_network", 1, P{"storage-no-gui-network", "QNetworkAccessManager"},
                      writes({{"src/workspace_qt/n.cpp", "#include <QNetworkAccessManager>\n"}})));
    p.push_back(plant("storage_links_network", 1, P{"storage-links-core-sql-only", "Qt6::Network"},
                      writes({{"src/workspace_qt/CMakeLists.txt",
                               "target_link_libraries(mg_workspace_qt PUBLIC mg_core Qt6::Core Qt6::Sql Qt6::Network)\n"}})));
    p.push_back(plant("wscli_includes_provider_header", 1, P{"wscli-no-gui-network", "src/cli_ws/c.cpp"},
                      writes({{"src/cli_ws/c.cpp", "#include \"midigenesis/qt/llm.h\"\n"}})));
    p.push_back(plant("wscli_links_gui_transitively", 1, P{"wscli-links-no-gui", "midigenesis_ws"},
                      writes({{"src/cli_ws/CMakeLists.txt", "target_link_libraries(mg_ws_cli PUBLIC mg_core mg_workspace_qt mg_gui)\n"
                                                            "target_link_libraries(midigenesis_ws PRIVATE mg_ws_cli)\n"}})));
    // MG-1196 T011 (owner decision, option A): midigenesis_ws may reach the service layer through the provider factory in
    // studio_host.cpp only; the MCP host may not, and raw network headers stay forbidden in the whole layer.
    p.push_back(plant("wscli_mcp_links_service", 1, P{"wscli-links-no-gui-network", "midigenesis_ws_mcp"},
                      writes({{"src/cli_ws/CMakeLists.txt", "target_link_libraries(midigenesis_ws_mcp PRIVATE mg_mcp mg_qtsupport)\n"}})));
    p.push_back(plant("wscli_includes_network", 1, P{"wscli-no-gui-network", "QNetworkAccessManager"},
                      writes({{"src/cli_ws/n.cpp", "#include <QNetworkAccessManager>\n"}})));
    p.push_back(plant("wscli_provider_factory_allowed", 0, P{},
                      writes({{"src/cli_ws/studio_host.cpp", "#include \"midigenesis/qt/provider_factory.h\"\n"}})));
    p.push_back(plant("wscli_provider_factory_other_file", 1, P{"wscli-no-gui-network", "src/cli_ws/h.cpp"},
                      writes({{"src/cli_ws/h.cpp", "#include \"midigenesis/qt/provider_factory.h\"\n"}})));
    p.push_back(plant("wscli_allowed_file_other_header", 1, P{"wscli-no-gui-network", "midigenesis/qt/llm.h"},
                      writes({{"src/cli_ws/studio_host.cpp", "#include \"midigenesis/qt/llm.h\"\n"}})));
    p.push_back(plant("store_write_outside_service", 1, P{"workspace-writes-service-only", "src/gui/edit.cpp:1"},
                      writes({{"src/gui/edit.cpp", "void f(StoreTransaction& tx){ tx.insertRevision(r); tx->setBranchHead(b, h); }\n"}})));
    p.push_back(plant("store_write_allowed_in_service", 0, P{},
                      writes({{"src/workspace/service.cpp", "void f(StoreTransaction& tx){ tx.insertRevision(r); }\n"},
                              {"src/workspace_qt/sqlite_store.cpp",
                               "Status T::insertRevision(const RevisionRecord& r) { return x; }\n"}})));
    p.push_back(plant("workspace_open_outside_hosts", 1,
                      P{"workspace-open-hosts-only", "src/gui/mainwindow.cpp:1", "src/qt/lib.cpp:1"},
                      writes({{"src/gui/mainwindow.cpp", "auto s = ws::SqliteWorkspaceStore::open(path);\n"},
                              {"src/qt/lib.cpp", "auto o = mg::ws::openWorkspaceDirectory(dir, v);\n"}})));
    p.push_back(plant("workspace_open_allowed_hosts", 0, P{},
                      writes({{"src/gui/document.cpp", "auto o = ws::openWorkspaceDirectory(dir, v);\n"},
                              {"src/cli_ws/ws_cli.cpp",
                               "auto s = SqliteWorkspaceStore::open(db, o);\nauto l = ProjectLock::tryAcquire(d, v);\n"}})));
    return p;
}

// MG-2005: dependencies reached through a helper file or target. Helpers lie in src/common, outside every layer.
std::vector<gov::Plant> indirectPlants() {
    using P = std::vector<std::string>;
    std::vector<gov::Plant> p;
    p.push_back(plant("indirect_include_through_helper", 1,
                      P{"ARCH core-no-qt src/core/a.cpp:2 QString through src/common/helper.h:3"},
                      writes({{"src/core/a.cpp", "#include <vector>\n#include \"common/helper.h\"\n"},
                              {"src/common/helper.h", "#pragma once\n// text\n#include <QString>\n"}})));
    p.push_back(plant("indirect_include_through_two_helpers", 1,
                      P{"ARCH core-no-network src/core/a.cpp:1 winsock2.h through src/common/one.h -> src/common/two.h:1"},
                      writes({{"src/core/a.cpp", "#include \"../common/one.h\"\n"},
                              {"src/common/one.h", "#include \"two.h\"\n"},
                              {"src/common/two.h", "#include <winsock2.h>\n"}})));
    p.push_back(plant("indirect_include_found_by_path_end", 1, P{"QWidget through src/common/deep/own.h:1"},
                      writes({{"src/core/a.cpp", "#include \"own.h\"\n"}, {"src/common/deep/own.h", "#include <QWidget>\n"}})));
    p.push_back(plant("indirect_include_reported_once", 1,
                      P{"src/core/a.cpp:1 QString through src/common/helper.h:1", "\n1 architecture problem(s)"},
                      writes({{"src/core/a.cpp", "#include \"common/helper.h\"\n"},
                              {"src/core/b.cpp", "#include \"common/helper.h\"\n"},
                              {"src/common/helper.h", "#include <QString>\n"}})));
    p.push_back(plant("indirect_clean_helpers_and_cycle_pass", 0, P{"architecture clean"},
                      writes({{"src/core/a.cpp", "#include \"common/one.h\"\n"},
                              {"src/common/one.h", "#include \"two.h\"\n#include <string>\n"},
                              {"src/common/two.h", "#include \"one.h\"\n"}})));
    p.push_back(plant("indirect_comment_in_helper_ignored", 0, P{"architecture clean"},
                      writes({{"src/core/a.cpp", "// #include \"common/bad.h\"\n#include \"common/helper.h\"\n"},
                              {"src/common/helper.h", "/* #include <QString> */\n"},
                              {"src/common/bad.h", "#include <QString>\n"}})));
    p.push_back(plant("approved_include_prints_notes", 0,
                      P{"NOTE wscli-no-gui-network src/cli_ws/studio_host.cpp:1 midigenesis/qt/llm.h through "
                        "include/midigenesis/qt/provider_factory.h:1 (approved include midigenesis/qt/provider_factory.h)",
                        "architecture clean"},
                      writes({{"src/cli_ws/studio_host.cpp", "#include \"midigenesis/qt/provider_factory.h\"\n"},
                              {"include/midigenesis/qt/provider_factory.h", "#include \"midigenesis/qt/llm.h\"\n"}})));
    p.push_back(plant("approved_include_through_helper_elsewhere", 1,
                      P{"ARCH wscli-no-gui-network src/cli_ws/h.cpp:1 midigenesis/qt/provider_factory.h through "
                        "src/common/host.h:1"},
                      writes({{"src/cli_ws/h.cpp", "#include \"common/host.h\"\n"},
                              {"src/common/host.h", "#include \"midigenesis/qt/provider_factory.h\"\n"}})));
    const std::string base = kBaseSrc;
    p.push_back(plant("indirect_link_through_helper_target", 1, P{"ARCH core-links-no-qt target:mg_core Qt6::Core"},
                      writes({{"src/CMakeLists.txt", base + "target_link_libraries(mg_core PUBLIC mg_helper)\n"
                                                            "target_link_libraries(mg_helper PUBLIC Qt6::Core)\n"}})));
    p.push_back(plant("indirect_link_through_conditions", 1,
                      P{"ARCH core-links-no-qt target:mg_core Qt6::Core", "ARCH core-links-no-qt target:mg_core Qt6::Gui"},
                      writes({{"src/CMakeLists.txt",
                               base + "target_link_libraries(mg_core PRIVATE $<LINK_ONLY:mg_helper> $<$<CONFIG:Debug>:Qt6::Gui>)\n"
                                      "target_link_libraries(mg_helper PUBLIC Qt6::Core)\n"}})));
    p.push_back(plant("indirect_link_through_alias", 1, P{"ARCH core-links-no-qt target:mg_core Qt6::Core"},
                      writes({{"src/CMakeLists.txt", base + "add_library(Mg::Helper ALIAS mg_helper)\n"
                                                            "target_link_libraries(mg_core PUBLIC Mg::Helper)\n"
                                                            "target_link_libraries(mg_helper PUBLIC Qt6::Core)\n"}})));
    p.push_back(plant("indirect_clean_links_pass", 0, P{"architecture clean"},
                      writes({{"src/CMakeLists.txt",
                               base + "add_library(Mg::Helper ALIAS mg_helper)\n"
                                      "target_link_libraries(mg_core PRIVATE Mg::Helper $<$<PLATFORM_ID:Linux>:dl>)\n"}})));
    return p;
}

std::vector<gov::Plant> allPlants() {
    auto p = plants();
    for (auto& x : indirectPlants()) p.push_back(std::move(x));
    return p;
}

int run(const Context& ctx) {
    if (const auto dir = gov::plantDir(ctx)) return gov::writePlants(allPlants(), *dir, ctx.root, "architecture");
    if (!gov::hasArg(ctx, "--indirect")) return runCheck(ctx);
    Cases cases("architecture-indirect");
    gov::runPlants(cases, indirectPlants(), ctx.root, &run);
    const int tree = runCheck(ctx);
    if (cases.failed()) {
        std::cout << "architecture indirect: " << cases.failed() << " of " << cases.total() << " planted cases failed\n";
        return kExitDefects;
    }
    if (tree == kExitOk) std::cout << "architecture indirect: OK (" << cases.total() << " planted cases)\n";
    return tree;
}

void selfTest(Cases& c, const Context& ctx) { gov::runPlants(c, allPlants(), ctx.root, &run); }

}  // namespace

MG_REPO_CHECK(architecture, "architecture", "MG-143 include/link/construct rules and ADRs (dependency-rules.json)", run,
              selfTest);

}  // namespace mg::repo_check
