// panels-docked (CTest governance.panels_docked / governance.panels_docked_selftest; MG-3030,
// specs/3030-mg-3030-cap-gui-studio-studio-screen-eng/contracts/panels-docked-check.md). No studio panel is left where
// a person can never open it, and no panel description still says it is not docked.
//
//   mg_repo_check panels-docked [--root DIR] [--self-test]
//
// Reads the studio sources in src/gui only (tests and other folders are out of scope), with plain text matching:
//   note     a comment line of a src/gui header holds the words "not docked yet" (any case);
//   unbuilt  a class whose name ends in "Panel" is defined in a src/gui header ("class XPanel :" or
//            "class XPanel final :"; a forward declaration "class XPanel;" is not a definition) and no src/gui .cpp
//            file other than the panel's own (same file name as its header) builds it with "new XPanel(",
//            "make_unique<XPanel>", "make_shared<XPanel>" or a local object at the start of a statement
//            ("XPanel name(" or "XPanel name{", as main.cpp builds the experiment monitor window); a namespace before
//            the name is allowed.
// There is no allow-list: a panel that is retired is removed with its file.
// Output: one "panels-docked: <kind> <file>[ <class>]" line per finding, then
// "panels docked: <n> panels, <m> headers, <k> findings"; exit 0 with 0 findings, 1 with findings, 2 when a file cannot
// be read. Read-only, offline, no process start.
#include <iostream>
#include <map>
#include <set>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

bool startsWith(std::string_view s, std::string_view p) { return s.substr(0, p.size()) == p; }
bool endsWith(std::string_view s, std::string_view p) { return s.size() >= p.size() && s.substr(s.size() - p.size()) == p; }
bool identChar(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; }

bool commentLine(std::string_view line) {
    const std::string t = trim(line);
    return startsWith(t, "//") || startsWith(t, "*") || startsWith(t, "/*");
}

// The file name without folder and extension ("src/gui/x_panel.h" -> "x_panel").
std::string stem(const std::string& rel) {
    const auto slash = rel.rfind('/');
    std::string name = slash == std::string::npos ? rel : rel.substr(slash + 1);
    const auto dot = name.rfind('.');
    return dot == std::string::npos ? name : name.substr(0, dot);
}

// Panel classes defined on one line: "class <Name>Panel :" or "class <Name>Panel final :".
void panelDefinitions(const std::string& line, std::vector<std::string>& out) {
    std::size_t at = 0;
    while ((at = line.find("class ", at)) != std::string::npos) {
        if (at > 0 && identChar(line[at - 1])) {
            at += 6;
            continue;
        }
        std::size_t b = at + 6, e = b;
        while (e < line.size() && identChar(line[e])) ++e;
        const std::string name = line.substr(b, e - b);
        const std::string rest = line.substr(e);
        if (endsWith(name, "Panel") && name.size() > 5 && (startsWith(rest, " :") || startsWith(rest, " final :")))
            out.push_back(name);
        at = e;
    }
}

// Whether a line builds `name`: "new [ns::]Name(", "make_unique<[ns::]Name>", "make_shared<[ns::]Name>", or a local
// object "[ns::]Name var(" / "[ns::]Name var{" as the first thing on the line.
bool buildsOnLine(const std::string& line, const std::string& name) {
    std::size_t at = 0;
    while ((at = line.find(name, at)) != std::string::npos) {
        const std::size_t end = at + name.size();
        const bool whole = (at == 0 || !identChar(line[at - 1])) && end < line.size();
        if (whole) {
            std::size_t b = at;  // step back over a namespace prefix such as "mg::gui::"
            while (b >= 2 && line[b - 1] == ':' && line[b - 2] == ':') {
                b -= 2;
                while (b > 0 && identChar(line[b - 1])) --b;
            }
            const std::string before = line.substr(0, b);
            if (line[end] == '(' && endsWith(before, "new ")) return true;
            if (line[end] == '>' && (endsWith(before, "make_unique<") || endsWith(before, "make_shared<"))) return true;
            if (line[end] == ' ' && trim(before).empty()) {  // a local object: Name var( or Name var{
                std::size_t v = end + 1;
                while (v < line.size() && identChar(line[v])) ++v;
                if (v > end + 1 && v < line.size() && (line[v] == '(' || line[v] == '{')) return true;
            }
        }
        at = end;
    }
    return false;
}

struct ScanResult {
    int exit = kExitOk;
    std::vector<std::string> lines;
};

ScanResult scan(const fs::path& root, const std::vector<std::string>& files) {
    ScanResult r;
    std::vector<std::string> headers, sources;
    for (const auto& f : files) {
        if (!startsWith(f, "src/gui/")) continue;
        if (endsWith(f, ".h")) headers.push_back(f);
        else if (endsWith(f, ".cpp")) sources.push_back(f);
    }
    std::map<std::string, std::string> text;
    for (const auto* list : {&headers, &sources})
        for (const auto& f : *list) {
            auto t = readText(root / pathFromUtf8(f));
            if (!t) {
                r.lines.push_back("panels-docked: cannot read " + f);
                r.exit = kExitError;
                return r;
            }
            text[f] = std::move(*t);
        }
    std::vector<std::string> findings;
    std::vector<std::pair<std::string, std::string>> panels;  // header, class
    for (const auto& h : headers) {
        bool noted = false;
        for (const auto& line : splitLines(text[h])) {
            if (commentLine(line)) {
                if (!noted && asciiLower(line).find("not docked yet") != std::string::npos) {
                    findings.push_back("panels-docked: note " + h);
                    noted = true;
                }
                continue;
            }
            std::vector<std::string> names;
            panelDefinitions(line, names);
            for (const auto& n : names) panels.push_back({h, n});
        }
    }
    for (const auto& [h, name] : panels) {
        bool built = false;
        for (const auto& s : sources) {
            if (stem(s) == stem(h)) continue;  // the panel's own file does not count
            for (const auto& line : splitLines(text[s]))
                if (!commentLine(line) && buildsOnLine(line, name)) {
                    built = true;
                    break;
                }
            if (built) break;
        }
        if (!built) findings.push_back("panels-docked: unbuilt " + h + " " + name);
    }
    r.lines = findings;
    r.lines.push_back("panels docked: " + std::to_string(panels.size()) + " panels, " + std::to_string(headers.size()) +
                      " headers, " + std::to_string(findings.size()) + " findings");
    r.exit = findings.empty() ? kExitOk : kExitDefects;
    return r;
}

int run(const Context& ctx) {
    const ScanResult r = scan(ctx.root, listFiles(ctx.root, ctx.files));
    for (const auto& l : r.lines) std::cout << l << "\n";
    return r.exit;
}

bool hasLine(const ScanResult& r, std::string_view needle) {
    for (const auto& l : r.lines)
        if (l.find(needle) != std::string::npos) return true;
    return false;
}

void selfTest(Cases& c, const Context&) {
    // Planted trees in a private temporary folder (TempTree removes it). The flagged words are split so this file
    // itself holds none of them in a comment of a src/gui header.
    const std::string phrase = std::string("Not docked") + " yet.";
    const std::string ghost = "#pragma once\nclass QWidget;\nnamespace mg::gui {\nclass GhostPanel : public QWidget {\n};\n}\n";
    const std::string host = "#include \"ghost_panel.h\"\nvoid host(QWidget* w) { auto* p = new mg::gui::GhostPanel(w); (void)p; }\n";
    auto runOn = [](const std::map<std::string, std::string>& files) {
        TempTree t("panels_docked");
        std::vector<std::string> list;
        for (const auto& [rel, body] : files) {
            t.write(rel, body);
            list.push_back(rel);
        }
        return scan(t.root(), list);
    };
    {  // 1: a header that still says it is not docked
        const ScanResult r = runOn({{"src/gui/ghost_panel.h", "#pragma once\n// A ghost panel. " + phrase + "\n"}});
        c.expect("note", r.exit == kExitDefects && hasLine(r, "panels-docked: note src/gui/ghost_panel.h"), "a header with the phrase");
    }
    {  // 2: a panel built nowhere
        const ScanResult r = runOn({{"src/gui/ghost_panel.h", ghost}, {"src/gui/ghost_panel.cpp", "mg::gui::GhostPanel* self() { return new mg::gui::GhostPanel(nullptr); }\n"}});
        c.expect("unbuilt", r.exit == kExitDefects && hasLine(r, "panels-docked: unbuilt src/gui/ghost_panel.h GhostPanel"),
                 "built only in its own file");
    }
    {  // 3: built only by a test: still a finding
        const ScanResult r = runOn({{"src/gui/ghost_panel.h", ghost}, {"tests/gui/test_ghost.cpp", host}});
        c.expect("tests-only", r.exit == kExitDefects && hasLine(r, "panels-docked: unbuilt src/gui/ghost_panel.h GhostPanel"),
                 "a test file does not count");
    }
    {  // 4: a forward declaration only is not a panel definition
        const ScanResult r = runOn({{"src/gui/other.h", "#pragma once\nclass GhostPanel;\nclass Other;\n"}});
        c.expect("forward-declaration", r.exit == kExitOk && hasLine(r, "panels docked: 0 panels, 1 headers, 0 findings"));
    }
    {  // 5: a clean tree: built by another studio file (make_unique form too), "docked" in another sense is not a note
        const ScanResult r = runOn({{"src/gui/ghost_panel.h", "// The panel is docked in the window again.\n" + ghost},
                                {"src/gui/host.cpp", host},
                                {"src/gui/box_panel.h", "class BoxPanel final : public QWidget {};\n"},
                                {"src/gui/box_host.cpp", "auto b = std::make_unique<BoxPanel>();\n"},
                                {"src/gui/local_panel.h", "class LocalPanel : public QWidget {};\n"},
                                {"src/gui/main.cpp", "int main() {\n    mg::gui::LocalPanel window(nullptr);\n}\n"}});
        c.expect("clean", r.exit == kExitOk && hasLine(r, "panels docked: 3 panels, 3 headers, 0 findings"));
    }
    {  // 6: a pointer or a return type is not a build
        const ScanResult r = runOn({{"src/gui/ghost_panel.h", ghost}, {"src/gui/user.cpp", "GhostPanel* find();\nGhostPanel* p = nullptr;\n"}});
        c.expect("not-a-build", r.exit == kExitDefects && hasLine(r, "panels-docked: unbuilt src/gui/ghost_panel.h GhostPanel"));
    }
}

}  // namespace
}  // namespace mg::repo_check

MG_REPO_CHECK(panels_docked, "panels-docked",
              "MG-3030: every studio panel is built in the studio, and no panel description says it is not docked yet",
              mg::repo_check::run, mg::repo_check::selfTest);
