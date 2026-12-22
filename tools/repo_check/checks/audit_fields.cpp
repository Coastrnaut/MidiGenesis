// audit-fields (CTest docs.audit_fields, docs.audit_fields_selftest; MG-849): recorded-field
// documentation check (fix after MG-180; research paper-code mismatch item 4). Port of the former
// scripts/audit_fields_doc_check.py with the same rules, lines and exit codes; its assert-based self-test is the set of
// planted cases below.
//   mg_repo_check audit-fields [--root DIR] [--self-test] [--plant DIR]
// The session audit (include/midigenesis/ai/audit.h) and the developer wire log (tests/tools/real_validation.h) each
// declare the exact JSON field lists they write, as `inline constexpr ... kName[] = {"a", "b"};` arrays. This check
// proves that docs/guides/privacy-security.md documents exactly the same lists: every table under the heading
// "## Recorded fields" whose first column names a list (`kName`) must hold that list's fields, backticked, in its
// second column, no more and no fewer. Output: `ERROR <detail>` per finding, then `audit_fields_doc_check: OK` or a
// count. --plant DIR writes planted roots for the parity record. No network, no process start.
#include <algorithm>
#include <iostream>
#include <map>
#include <regex>
#include <set>

#include "a11y_text.h"
#include "helpers/py_json.h"
#include "repo_check.h"
#include "ux_json.h"

namespace mg::repo_check {
namespace {

const char* kDocPath = "docs/guides/privacy-security.md";
const std::vector<std::pair<std::string, std::string>> kSources = {
    {"kAuditRecordFields", "include/midigenesis/ai/audit.h"},
    {"kAuditRecordOptionalFields", "include/midigenesis/ai/audit.h"},
    {"kAuditTranscriptFields", "include/midigenesis/ai/audit.h"},
    {"kRunSetupFields", "include/midigenesis/ai/audit.h"},
    {"kWireDispatchFields", "tests/tools/real_validation.h"},
    {"kWireDispatchOptionalFields", "tests/tools/real_validation.h"},
    {"kWireResultFields", "tests/tools/real_validation.h"},
    {"kWireResultOptionalFields", "tests/tools/real_validation.h"},
    {"kWireNoticeFields", "tests/tools/real_validation.h"},
};
const char* kHeading = "## Recorded fields";

using Lists = std::map<std::string, std::vector<std::string>>;

std::vector<std::string> findAll(const std::string& s, const std::regex& re) {
    std::vector<std::string> out;
    for (std::sregex_iterator m(s.begin(), s.end(), re), e; m != e; ++m) out.push_back((*m)[1].str());
    return out;
}

Lists codeLists(const std::string& text) {
    static const std::regex arr(R"(\b(k[A-Za-z]+Fields)\s*(?:\[\s*\])?\s*=\s*\{([^}]*)\})");
    static const std::regex lit("\"([^\"]*)\"");
    Lists out;
    for (std::sregex_iterator m(text.begin(), text.end(), arr), e; m != e; ++m)
        out[(*m)[1].str()] = findAll((*m)[2].str(), lit);
    return out;
}

Lists docLists(const std::string& text) {
    static const std::regex name("`(k[A-Za-z]+Fields)`");
    static const std::regex tick("`([^`]+)`");
    Lists out;
    bool inside = false;
    for (const auto& line : splitLines(text)) {
        if (line.rfind("## ", 0) == 0) {
            inside = py::strip(line) == kHeading;
            continue;
        }
        if (!inside || line.rfind("|", 0) != 0) continue;
        const auto cells = a11y::cells(py::strip(line));
        if (cells.size() < 2) continue;
        std::smatch m;
        if (std::regex_match(cells[0], m, name)) out[m[1].str()] = findAll(cells[1], tick);
    }
    return out;
}

std::vector<std::string> compare(const Lists& code, const Lists& doc) {
    std::vector<std::string> errors;
    for (const auto& [name, src] : kSources) {
        const auto c = code.find(name);
        if (c == code.end()) {
            errors.push_back(name + ": not declared in " + src);
            continue;
        }
        const auto d = doc.find(name);
        if (d == doc.end()) {
            errors.push_back(name + ": no row in the '" + kHeading + "' tables of " + kDocPath);
            continue;
        }
        const std::set<std::string> unique(c->second.begin(), c->second.end());
        if (unique.size() != c->second.size()) errors.push_back(name + ": duplicate field in code");
        std::vector<std::string> missing, extra;
        for (const auto& f : c->second)
            if (std::find(d->second.begin(), d->second.end(), f) == d->second.end()) missing.push_back(f);
        for (const auto& f : d->second)
            if (std::find(c->second.begin(), c->second.end(), f) == c->second.end()) extra.push_back(f);
        if (!missing.empty()) errors.push_back(name + ": documented list lacks " + ux::pyReprList(missing));
        if (!extra.empty()) errors.push_back(name + ": documented list has fields the code does not write " + ux::pyReprList(extra));
    }
    return errors;
}

std::vector<std::string> sourceFiles() {
    std::set<std::string> s;
    for (const auto& [_, rel] : kSources) s.insert(rel);
    return {s.begin(), s.end()};
}

std::vector<std::string> check(const fs::path& root) {
    Lists code;
    for (const auto& rel : sourceFiles()) {
        const auto t = ux::readUniversal(root / pathFromUtf8(rel));
        if (!t) return {"missing source " + rel};
        for (auto& [k, v] : codeLists(*t)) code[k] = v;
    }
    const auto doc = ux::readUniversal(root / pathFromUtf8(kDocPath));
    if (!doc) return {std::string("missing ") + kDocPath};
    return compare(code, docLists(*doc));
}

int writePlants(const fs::path& root, const fs::path& dir) {
    std::map<std::string, std::string> base;
    for (const auto& rel : sourceFiles()) base[rel] = ux::readUniversal(root / pathFromUtf8(rel)).value_or("");
    base[kDocPath] = ux::readUniversal(root / pathFromUtf8(kDocPath)).value_or("");
    const std::string doc = base[kDocPath];
    // Planted roots: first documented field of kAuditRecordFields removed, an extra field, the kWireResultFields row
    // removed, and the wire-log source missing.
    std::vector<std::pair<std::string, std::map<std::string, std::string>>> plants;
    auto withDoc = [&](const std::string& d) {
        auto m = base;
        m[kDocPath] = d;
        return m;
    };
    std::string lacks = doc, extra = doc, norow;
    {
        bool doneLacks = false, doneExtra = false;
        std::string l, x;
        for (const auto& line : splitLines(doc)) {
            std::string a = line, b = line;
            if (line.rfind("| `kAuditRecordFields` |", 0) == 0) {
                if (!doneLacks) {
                    const auto p = a.find("`seq`, ");
                    if (p != std::string::npos) a.erase(p, 7);
                    doneLacks = true;
                }
                if (!doneExtra) {
                    const auto p = b.find("`seq`, ");
                    if (p != std::string::npos) b.insert(p + 7, "`planted_field_mg849`, ");
                    doneExtra = true;
                }
            }
            l += a + "\n";
            x += b + "\n";
            if (line.rfind("| `kWireResultFields` |", 0) != 0) norow += line + "\n";
        }
        lacks = l;
        extra = x;
    }
    plants.emplace_back("01-documented_list_lacks_a_field", withDoc(lacks));
    plants.emplace_back("02-documented_extra_field", withDoc(extra));
    plants.emplace_back("03-missing_row", withDoc(norow));
    auto missingSource = base;
    missingSource.erase("tests/tools/real_validation.h");
    plants.emplace_back("04-missing_source", missingSource);
    for (const auto& [name, files] : plants) {
        std::error_code ec;
        fs::remove_all(dir / name, ec);
        for (const auto& [rel, text] : files) ux::writeLf(dir / name / pathFromUtf8(rel), text);
    }
    std::cout << "audit-fields: " << plants.size() << " planted roots written to " << utf8(dir) << "\n";
    return kExitOk;
}

int run(const Context& ctx) {
    for (std::size_t k = 0; k + 1 < ctx.args.size(); ++k)
        if (ctx.args[k] == "--plant") return writePlants(ctx.root, pathFromUtf8(ctx.args[k + 1]));
    const auto errors = check(ctx.root);
    for (const auto& e : errors) std::cout << "ERROR " << e << "\n";
    if (!errors.empty()) {
        std::cout << "audit_fields_doc_check: " << errors.size() << " finding(s)\n";
        return kExitDefects;
    }
    std::cout << "audit_fields_doc_check: OK\n";
    return kExitOk;
}

bool anyContains(const std::vector<std::string>& v, const std::string& needle) {
    return std::any_of(v.begin(), v.end(), [&](const std::string& e) { return e.find(needle) != std::string::npos; });
}

void selfTest(Cases& c, const Context&) {
    const auto code = codeLists(
        "// names kAuditRecordFields and, later, kWireDispatchFields in a comment\n"
        "inline constexpr const char* kAuditRecordFields[] = {\"seq\", \"model\"};\n"
        "inline constexpr std::array<std::string_view, 1> kWireDispatchFields = {\"id\"};");
    const bool okCode = code == Lists{{"kAuditRecordFields", {"seq", "model"}}, {"kWireDispatchFields", {"id"}}};
    c.expect("code lists ignore comment names and read both array forms", okCode);
    const auto doc = docLists(
        "## Recorded fields\n\n| List | Fields |\n|---|---|\n| `kAuditRecordFields` | `seq`, `model` |\n"
        "## Next\n| `kWireDispatchFields` | `ignored` |\n");
    const bool okDoc = doc == Lists{{"kAuditRecordFields", {"seq", "model"}}};
    c.expect("doc lists read only the Recorded fields section", okDoc);
    Lists base;
    for (const auto& [n, _] : kSources) base[n] = {"a"};
    const bool okEqual = compare(base, base).empty();
    c.expect("equal lists give no finding", okEqual);
    auto lacks = base;
    lacks["kAuditRecordFields"] = {};
    const bool okLacks = anyContains(compare(base, lacks), "lacks");
    c.expect("a missing documented field is reported", okLacks);
    auto extra = base;
    extra["kAuditRecordFields"] = {"a", "b"};
    const bool okExtra = anyContains(compare(base, extra), "does not write");
    c.expect("an extra documented field is reported", okExtra);
    auto norow = base;
    norow.erase("kWireResultFields");
    const bool okRow = anyContains(compare(base, norow), "no row");
    c.expect("a missing row is reported", okRow);
    if (okCode && okDoc && okEqual && okLacks && okExtra && okRow) std::cout << "audit_fields_doc_check: self-test OK\n";
}

}  // namespace

MG_REPO_CHECK(audit_fields, "audit-fields", "recorded audit and wire-log field lists equal the privacy guide's tables",
              run, selfTest);

}  // namespace mg::repo_check
