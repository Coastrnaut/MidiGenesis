#pragma once
// MG-3792, MG-3809: the complete MGL examples of a guide text, and what `midigenesis mgl validate --lint` says about one plan.
// mg_core only (Qt-free), offline.
#include <algorithm>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/mgl/ast.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/lint.h"

namespace example_report {

using namespace mg;

// Complete plans in fenced blocks: a fence line exactly "```mgl" or "```text", text starting with "MGL 1".
inline std::vector<std::string> mglBlocks(const std::string& md) {
    std::vector<std::string> out;
    std::string cur, line;
    bool in = false, keep = false;
    std::istringstream s(md);
    while (std::getline(s, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!in && line.rfind("```", 0) == 0) { in = true; keep = line == "```mgl" || line == "```text"; cur.clear(); continue; }
        if (in && line == "```") {
            in = false;
            if (keep && cur.rfind("MGL 1", 0) == 0) out.push_back(cur);
            continue;
        }
        if (in) cur += line + "\n";
    }
    return out;
}

struct Report {
    bool parsed = false;
    mgl::Document doc;
    std::vector<std::string> keys;   // "<line> <code>" of every error and warning
    std::vector<std::string> lines;  // the same, readable
    std::size_t skipped = 0;
};

inline Report examine(const std::string& text) {
    Report r;
    const auto check = mgl::checkPlan(text);
    for (const auto& d : check.diagnostics) {
        if (d.severity == mgl::Severity::Note) continue;
        const std::string key = std::to_string(d.location.line) + " " + d.code;
        if (std::find(r.keys.begin(), r.keys.end(), key) != r.keys.end()) continue;
        r.keys.push_back(key);
        r.lines.push_back(mgl::formatDiagnostic(d));
    }
    if (!check.document) return r;
    r.parsed = true;
    r.doc = *check.document;
    mgl::LintOptions options;
    options.engineCells = true;  // as `mgl validate --lint`
    const auto lint = mgl::lintPlan(r.doc, options);
    for (const auto& f : lint.findings) {
        r.keys.push_back(std::to_string(f.location.line) + " " + f.rule);
        r.lines.push_back(mgl::formatLintFinding(f));
    }
    r.skipped = lint.rulesSkipped.size();
    for (const auto& [rule, why] : lint.rulesSkipped) r.lines.push_back("skipped " + rule + ": " + why);
    return r;
}

}  // namespace example_report
