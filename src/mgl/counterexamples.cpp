// MG-2708: typed counterexamples and the keep list of a repair turn.
#include "midigenesis/mgl/counterexamples.h"

#include <algorithm>
#include <cstdint>
#include <utility>

#include "midigenesis/mgl/diagnostic_registry.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/lexer.h"
#include "midigenesis/mgl/lint.h"

namespace mg::mgl {

namespace {

constexpr const char* kRequiredDefault = "a plan that passes this check";
constexpr const char* kSpace = " \t\r\n";

bool isJsonPlan(std::string_view text) {
    if (text.rfind("\xEF\xBB\xBF", 0) == 0) text.remove_prefix(3);
    const auto first = text.find_first_not_of(kSpace);
    return first != std::string_view::npos && text[first] == '{';
}

// "TRACK BASS" from the tokens at `i`; the first word alone when no name follows it on the same line.
std::string statementName(const std::vector<Token>& tokens, std::size_t i) {
    std::string name = tokens[i].text;
    if (i + 1 >= tokens.size() || tokens[i + 1].loc.line != tokens[i].loc.line) return name;
    static const std::vector<std::string> named = {"SECTION", "HARMONY", "THEME", "TRACK", "PHRASE", "PATCH"};
    const bool hasName = std::find(named.begin(), named.end(), name) != named.end();
    if (hasName && (tokens[i + 1].kind == TokenKind::Identifier || tokens[i + 1].kind == TokenKind::Symbol ||
                    tokens[i + 1].kind == TokenKind::Keyword || tokens[i + 1].kind == TokenKind::String))
        name += " " + tokens[i + 1].text;
    return name;
}

const PlanStatement* statementAt(const std::vector<PlanStatement>& statements, int line) {
    const PlanStatement* found = nullptr;
    for (const PlanStatement& s : statements)
        if (line >= s.firstLine && line <= s.lastLine) found = &s;
    return found;
}

}  // namespace

std::vector<PlanStatement> planStatements(std::string_view plan) {
    std::vector<PlanStatement> out;
    if (isJsonPlan(plan)) return out;
    const LexResult lexed = lex(plan);
    int depth = 0;
    int lastTokenLine = 0;
    for (std::size_t i = 0; i < lexed.tokens.size(); ++i) {
        const Token& t = lexed.tokens[i];
        if (t.kind == TokenKind::EndOfInput) break;
        if (depth == 0 && t.kind == TokenKind::Keyword && t.loc.line != lastTokenLine) {
            PlanStatement s;
            s.name = statementName(lexed.tokens, i);
            s.firstLine = t.loc.line;
            s.start = t.loc.offset;
            if (!out.empty()) out.back().end = t.loc.offset;
            out.push_back(std::move(s));
        }
        if (t.kind == TokenKind::LBrace) ++depth;
        if (t.kind == TokenKind::RBrace && depth > 0) --depth;
        lastTokenLine = t.loc.line;
        if (!out.empty()) out.back().lastLine = t.loc.line;
    }
    if (!out.empty()) out.back().end = plan.size();
    for (PlanStatement& s : out) {
        s.text = std::string(plan.substr(s.start, s.end - s.start));
        const auto last = s.text.find_last_not_of(kSpace);
        s.text.resize(last == std::string::npos ? 0 : last + 1);
        s.end = s.start + s.text.size();
        std::erase(s.text, '\r');  // so that the same words compare equal with either line ending
    }
    return out;
}

std::string counterexampleType(const std::string& code) {
    if (code.rfind("lint.", 0) == 0) return "lint";
    const DiagnosticCodeInfo* known = findDiagnosticCode(code);
    return known ? known->stage : std::string("rule");
}

PlanCounterexample counterexampleOf(const Diagnostic& d) {
    PlanCounterexample c;
    c.type = counterexampleType(d.code);
    c.hard = d.severity == Severity::Error;
    c.code = d.code;
    c.line = d.location.line;
    c.column = d.location.column;
    if (!d.location.known()) c.statement = d.path;
    c.found = d.message;
    c.required = !d.hint.empty() ? d.hint : !d.fixes.empty() ? d.fixes.front().rationale : std::string();
    return c;
}

PlanCounterexamples counterexampleSet(std::string_view plan, const std::vector<PlanCounterexample>& all) {
    PlanCounterexamples set;
    const std::vector<PlanStatement> statements = planStatements(plan);
    std::vector<const PlanStatement*> broken;
    for (const bool hard : {true, false}) {
        std::size_t listed = 0;
        for (const PlanCounterexample& given : all) {
            if (given.hard != hard) continue;
            const PlanStatement* at = given.line > 0 ? statementAt(statements, given.line) : nullptr;
            if (hard && at) broken.push_back(at);
            if (listed == kMaxCounterexamples) {
                ++(hard ? set.hardLeftOut : set.softLeftOut);
                continue;
            }
            ++listed;
            PlanCounterexample c = given;
            if (at) c.statement = at->name;
            if (c.required.empty()) c.required = kRequiredDefault;
            set.list.push_back(std::move(c));
        }
    }
    for (const PlanStatement& s : statements)
        if (std::find(broken.begin(), broken.end(), &s) == broken.end()) set.keep.push_back(s.name);
    set.keepChecked = loadPlanSource(plan).document.has_value();
    return set;
}

PlanCounterexamples planCounterexamples(std::string_view plan) {
    std::vector<PlanCounterexample> all;
    const PlanCheck checked = checkPlan(plan);  // its problems carry their fixes
    for (const Diagnostic& d : checked.diagnostics)
        if (d.severity != Severity::Note) all.push_back(counterexampleOf(d));
    if (checked.document) {
        for (const LintFinding& f : lintPlan(*checked.document).findings) {
            PlanCounterexample c;
            c.type = "lint";
            c.hard = false;
            c.code = f.rule;
            c.line = f.location.line;
            c.column = f.location.column;
            if (!f.location.known()) c.statement = f.path;
            c.found = f.message;
            c.required = f.hint;
            all.push_back(std::move(c));
        }
    }
    return counterexampleSet(plan, all);
}

std::vector<std::string> changedKeptStatements(const PlanCounterexamples& set, std::string_view plan, std::string_view repaired) {
    // Each statement of the reply answers for one statement of the plan, so two equal names are told apart by their number.
    std::vector<PlanStatement> after = planStatements(repaired);
    std::vector<std::string> keep = set.keep;
    for (const PlanStatement& s : planStatements(plan)) {
        const auto kept = std::find(keep.begin(), keep.end(), s.name);
        if (kept == keep.end()) continue;
        const auto same = std::find_if(after.begin(), after.end(),
                                       [&s](const PlanStatement& a) { return a.name == s.name && a.text == s.text; });
        if (same != after.end()) {
            after.erase(same);
            keep.erase(kept);
        }
    }
    return keep;
}

std::string counterexamplesText(const PlanCounterexamples& set) {
    std::string out = "Counterexamples (fix every hard one; a soft one only when it does not break a hard one):";
    std::size_t number = 0;
    for (const PlanCounterexample& c : set.list) {
        out += "\n" + std::to_string(++number) + ". " + (c.hard ? "hard" : "soft") + " | " + c.type + " | " + c.code + " | ";
        if (c.line > 0) out += "line " + std::to_string(c.line) + " column " + std::to_string(c.column);
        else out += c.statement.empty() ? "place not known" : "at " + c.statement;
        if (c.line > 0 && !c.statement.empty()) out += " in " + c.statement;
        out += " | found: " + c.found + " | required: " + c.required;
    }
    if (set.list.empty()) out += " none";
    if (set.hardLeftOut > 0) out += "\n... " + std::to_string(set.hardLeftOut) + " more hard ones left out";
    if (set.softLeftOut > 0) out += "\n... " + std::to_string(set.softLeftOut) + " more soft ones left out";
    out += "\nKeep these statements exactly as they are: ";
    for (std::size_t i = 0; i < set.keep.size(); ++i) out += (i ? ", " : "") + set.keep[i];
    if (set.keep.empty()) out += "none";
    if (!set.keep.empty() && !set.keepChecked) out += " (not checked, because the plan does not load)";
    return out;
}

Json counterexamplesJson(const PlanCounterexamples& set) {
    const auto count = [](std::size_t n) { return Json(static_cast<std::uint64_t>(n)); };
    Json j = Json::object();
    j["schema"] = kCounterexamplesSchema;
    Json list = Json::array();
    for (const PlanCounterexample& c : set.list) {
        Json o = Json::object();
        o["type"] = c.type;
        o["constraint"] = c.hard ? "hard" : "soft";
        o["code"] = c.code;
        if (c.line > 0) {
            o["line"] = Json(c.line);
            o["column"] = Json(c.column);
        }
        if (!c.statement.empty()) o["statement"] = c.statement;
        o["found"] = c.found;
        o["required"] = c.required;
        list.push(std::move(o));
    }
    j["counterexamples"] = std::move(list);
    Json left = Json::object();
    left["hard"] = count(set.hardLeftOut);
    left["soft"] = count(set.softLeftOut);
    j["left_out"] = std::move(left);
    Json keep = Json::array();
    for (const std::string& name : set.keep) keep.push(Json(name));
    j["keep"] = std::move(keep);
    j["keep_checked"] = Json(set.keepChecked);
    return j;
}

}  // namespace mg::mgl
