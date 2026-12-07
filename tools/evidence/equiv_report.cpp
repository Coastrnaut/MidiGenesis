// `mg_evidence equiv report COMPARISON [--out FILE]` (MG-907 FR-010): the per-entry equivalence log in Markdown.
// Values of a field whose last key is estimate, interval, p, p_raw, hl, mde, outcome or holm_p, and every value
// under result.json's primary and secondary blocks, are written `<withheld>` (no-peek, equivalence-checklist 5.5):
// research reads verdicts and paths, never an S-run estimate.
#include "equiv.h"

#include "canonjson.h"

#include <set>

namespace mgevidence {

namespace {

const std::set<std::string> kWithheld = {"estimate", "interval", "p", "p_raw", "hl", "mde", "outcome", "holm_p"};

// The last object key of a `$.a[0].b` / `$["x y"][1]` path.
std::string lastKey(std::string path) {
    while (!path.empty() && path.back() == ']') {
        const std::size_t open = path.rfind('[');
        if (open == std::string::npos) break;
        const std::string inner = path.substr(open + 1, path.size() - open - 2);
        if (!inner.empty() && inner[0] == '"') {
            std::string why;
            const auto v = parseJson(inner, &why);
            return v && v->isString() ? v->asString() : std::string();
        }
        path.erase(open);
    }
    const std::size_t dot = path.rfind('.');
    return dot == std::string::npos ? std::string() : path.substr(dot + 1);
}

std::string cell(std::string s) {
    std::string out;
    for (char c : s) {
        if (c == '|') out += "\\|";
        else if (c == '\n' || c == '\r') out += ' ';
        else out.push_back(c);
    }
    return out;
}

// Withheld: a field named in kWithheld anywhere, and every value under result.json's primary and secondary blocks
// (estimates of the analysis, whatever their key).
std::string value(const mg::Json& d, const char* side) {
    const std::string path = d["path"].asString();
    const bool block = d["file"].asString() == "result.json" &&
                       (path.rfind("$.primary", 0) == 0 || path.rfind("$.secondary", 0) == 0);
    if (block || kWithheld.count(lastKey(path))) return "<withheld>";
    return dumps(d[side], Form::Compact);
}

}  // namespace

std::string reportMarkdown(const mg::Json& in) {
    const bool isRun = in["schema"].asString() == "mg.evidence.equiv.run/1";
    const mg::Json& c = isRun ? in["comparison"] : in;
    std::string md = "# Equivalence log";
    if (isRun) md += " " + in["entry"].asString();
    md += "\n\n";
    if (isRun) {
        md += "- Entry: " + in["entry"].asString() + "\n";
        md += "- Old revision: " + in["old_rev"].asString() + "\n";
        md += "- New commit: " + in["new_commit"].asString() + "\n";
        std::string inputs;
        for (const auto& i : in["inputs"].asArray()) inputs += (inputs.empty() ? "" : ", ") + i["path"].asString();
        md += "- Inputs: " + (inputs.empty() ? std::string("none named") : inputs) + "\n";
    }
    md += "- Old: " + c["folders"]["old"].asString() + "\n";
    md += "- New: " + c["folders"]["new"].asString() + "\n";
    md += "- Class: " + c["class"].asString() + "\n";
    md += "- Verdict: " + c["verdict"].asString() + "\n";
    const auto& n = c["counts"];
    md += "- Fields: identical " + std::to_string(n["identical"].asInt()) + ", within_tolerance " +
          std::to_string(n["within_tolerance"].asInt()) + ", different " + std::to_string(n["different"].asInt()) +
          ", not_reproduced " + std::to_string(n["not_reproduced"].asInt()) + "\n";
    std::string excluded;
    for (const auto& e : c["excluded"].asArray()) excluded += (excluded.empty() ? "" : ", ") + e.asString();
    md += "- Excluded fields: " + (excluded.empty() ? std::string("none") : excluded) + "\n\n";
    md += "| file | verdict | fields | first difference |\n|---|---|---|---|\n";
    for (const auto& f : c["files"].asArray()) {
        std::string first = "-";
        const auto& d = f["first_difference"];
        if (d.isObject())
            first = "`" + d["path"].asString() + "` old " + value(d, "old") + " new " + value(d, "new") + " (" +
                    d["cause"].asString() + ")";
        md += "| " + cell(f["path"].asString()) + " | " + f["verdict"].asString() + " | " +
              std::to_string(f["fields_compared"].asInt()) + " | " + cell(first) + " |\n";
    }
    return md;
}

}  // namespace mgevidence
