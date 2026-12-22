// The part `ledger` of research-records (MG-3444, governance.research_ledger_schema): the research ledger has the
// fields, ids, status words and parents that research's schema (RP-723) asks for. All failures of a run are listed.
// MG-2149: a status must be one of the four words exactly (free text fails), and every evidence text is read into
// pointers (paths with an optional :line, :line-line or #anchor, and commit ids); a pointer written as an absolute path,
// with a backslash, with a `..` segment or naming line 0 fails. Evidence texts without a pointer are counted, not failed.
// Not checked: whether evidence paths exist, titles, progress text and finding locators.
#include <algorithm>
#include <iostream>
#include <map>

#include "research_records.h"

namespace mg::repo_check::research {
namespace {

constexpr const char* kSchema = "midigenesis.paper.ledger.v1";
const std::vector<std::string> kTopLevel = {"schema", "scope", "baseline", "current", "next_action", "features",
                                            "history"};
const std::vector<std::string> kStatusWords = {"pending", "in_progress", "done", "superseded"};
const std::vector<std::string> kRequiredTexts = {"id", "title", "acceptance", "status"};
// Every item field of the schema's table (RP-723 section 3). Another field gives a note, never a failure.
const std::set<std::string> kNamedFields = {
    "id",       "title",    "acceptance",  "status",         "evidence",       "kind",
    "priority", "parent",   "question",    "action",         "rev",            "findings",
    "spec",     "progress", "blockers",    "blockers_history", "baseline",     "description",
    "findings_table", "findings_rows", "superseded_by", "note", "outcome"};

bool isText(const Json& value) { return value.isString() && !value.asString().empty(); }

std::vector<std::string> parentIds(const Json& item) {
    std::vector<std::string> ids;
    if (!isText(item["parent"])) return ids;
    const std::string text = item["parent"].asString();
    std::size_t start = 0;
    while (true) {
        const std::size_t bar = text.find('|', start);
        ids.push_back(trim(text.substr(start, bar == std::string::npos ? bar : bar - start)));
        if (bar == std::string::npos) return ids;
        start = bar + 1;
    }
}

// ---- MG-2149: evidence pointers ----
bool isLower(char c) { return c >= 'a' && c <= 'z'; }
bool isDigitChar(char c) { return c >= '0' && c <= '9'; }
bool isAlnum(char c) { return isLower(c) || isDigitChar(c) || (c >= 'A' && c <= 'Z'); }

bool isCommit(const std::string& w) {
    if (w.size() < 7 || w.size() > 40) return false;
    bool letter = false, digit = false;
    for (char c : w) {
        if (isDigitChar(c)) digit = true;
        else if (c >= 'a' && c <= 'f') letter = true;
        else return false;
    }
    return letter && digit;
}

// The word without a trailing ":N", ":N-M" or "#anchor".
std::string withoutLocator(const std::string& w) {
    const auto hash = w.find('#');
    if (hash != std::string::npos && hash > 0) return w.substr(0, hash);
    const auto colon = w.rfind(':');
    if (colon == std::string::npos || colon == 0 || colon + 1 == w.size()) return w;
    const std::string tail = w.substr(colon + 1);
    const auto dash = tail.find('-');
    const auto allDigits = [](const std::string& t) {
        return !t.empty() && std::all_of(t.begin(), t.end(), isDigitChar);
    };
    if (allDigits(tail.substr(0, dash)) && (dash == std::string::npos || allDigits(tail.substr(dash + 1))))
        return w.substr(0, colon);
    return w;
}

bool isPath(const std::string& w) {
    const std::string base = withoutLocator(w);
    if (std::none_of(base.begin(), base.end(), isLower)) return false;
    if (base.find('/') != std::string::npos) return true;
    const auto dot = base.rfind('.');
    if (dot == std::string::npos || dot == 0) return false;
    const std::string ext = base.substr(dot + 1);
    return !ext.empty() && ext.size() <= 5 && std::all_of(ext.begin(), ext.end(), isAlnum);
}

struct Pointer {
    std::string word;
    bool commit = false;
};

// The pointers of one evidence text: its words without a leading "(" and trailing ",;:)".
std::vector<Pointer> evidencePointers(const std::string& text) {
    std::vector<Pointer> out;
    std::size_t at = 0;
    while (at < text.size()) {
        while (at < text.size() && (text[at] == ' ' || text[at] == '\t' || text[at] == '\n')) ++at;
        std::size_t end = at;
        while (end < text.size() && text[end] != ' ' && text[end] != '\t' && text[end] != '\n') ++end;
        std::string w = text.substr(at, end - at);
        at = end;
        while (!w.empty() && w.front() == '(') w.erase(0, 1);
        while (!w.empty() && std::string(",;:)").find(w.back()) != std::string::npos) w.pop_back();
        if (w.empty()) continue;
        if (isCommit(w)) out.push_back({w, true});
        else if (isPath(w)) out.push_back({w, false});
    }
    return out;
}

// Why a pointer is written wrongly, or empty.
std::string pointerProblem(const std::string& w) {
    const bool letterColon = w.size() >= 2 && ((w[0] >= 'a' && w[0] <= 'z') || (w[0] >= 'A' && w[0] <= 'Z')) && w[1] == ':';
    if (w.front() == '/' || letterColon) return "absolute";
    if (w.find('\\') != std::string::npos) return "written with a backslash";
    if (w == ".." || w.rfind("../", 0) == 0 || w.find("/../") != std::string::npos ||
        (w.size() >= 3 && w.compare(w.size() - 3, 3, "/..") == 0))
        return "outside the repository";
    const std::string base = withoutLocator(w);
    if (base.size() < w.size() && w[base.size()] == ':') {
        const std::string line = w.substr(base.size() + 1);
        if (line == "0" || line.rfind("0-", 0) == 0) return "line 0";
    }
    return {};
}

struct EvidenceCounts {
    int entries = 0, withPointer = 0, paths = 0, commits = 0, textOnly = 0;
};

using Parents = std::map<std::string, std::vector<std::string>>;

// True when a walk along the parents of `start` comes back to it.
bool leadsBack(const Parents& parents, const std::string& start) {
    std::set<std::string> seen;
    std::vector<std::string> next = parents.at(start);
    while (!next.empty()) {
        const std::string id = next.back();
        next.pop_back();
        if (id == start) return true;
        const auto found = parents.find(id);
        if (found == parents.end() || !seen.insert(id).second) continue;
        next.insert(next.end(), found->second.begin(), found->second.end());
    }
    return false;
}

struct Findings {
    Reporter failures;
    std::map<std::string, int> perStatus;
    std::map<std::string, int> unnamedFields;
    EvidenceCounts evidence;          // MG-2149
    Parents parents;                  // of every well-formed id
    std::vector<std::string> order;   // those ids in file order
};

bool topLevelTypeIsRight(const std::string& name, const Json& value) {
    if (name == "features" || name == "history") return value.isArray();
    if (name == "current" && value.isNull()) return true;
    return isText(value);
}

void checkTopLevel(const Json& ledger, Findings& f) {
    for (const auto& name : kTopLevel) {
        if (!ledger.contains(name)) f.failures.raw("top level: missing field " + name);
        else if (!topLevelTypeIsRight(name, ledger[name]))
            f.failures.raw("top level: field " + name + " has the wrong type or is empty");
    }
    if (isText(ledger["schema"]) && ledger["schema"].asString() != kSchema)
        f.failures.raw("top level: unknown schema \"" + ledger["schema"].asString() + "\"");
    if (ledger["features"].isArray() && ledger["features"].asArray().empty()) f.failures.raw("top level: no items");
}

void checkItem(const Json& item, std::size_t position, Findings& f) {
    const std::string id = item["id"].asString();
    const std::string place = "item " + std::to_string(position);
    const std::string name = isResearchId(id) ? id : place;
    for (const auto& field : kRequiredTexts) {
        if (!item.contains(field)) f.failures.raw(name + ": missing field " + field);
        else if (!isText(item[field])) f.failures.raw(name + ": field " + field + " has the wrong type or is empty");
    }
    if (!item.contains("evidence")) {
        f.failures.raw(name + ": missing field evidence");
    } else {
        const auto& list = item["evidence"];
        if (!list.isArray() || !std::all_of(list.asArray().begin(), list.asArray().end(), isText)) {
            f.failures.raw(name + ": field evidence has the wrong type or is empty");
        } else {
            for (const auto& entry : list.asArray()) {
                const auto pointers = evidencePointers(entry.asString());
                ++f.evidence.entries;
                ++(pointers.empty() ? f.evidence.textOnly : f.evidence.withPointer);
                for (const auto& p : pointers) {
                    ++(p.commit ? f.evidence.commits : f.evidence.paths);
                    const std::string problem = p.commit ? std::string() : pointerProblem(p.word);
                    if (!problem.empty())
                        f.failures.raw(name + ": evidence pointer \"" + p.word + "\" is " + problem);
                }
            }
        }
    }
    if (item.contains("parent") && !item["parent"].isNull() && !isText(item["parent"]))
        f.failures.raw(name + ": field parent has the wrong type or is empty");

    if (isResearchId(id)) {
        if (!f.parents.emplace(id, parentIds(item)).second) f.failures.raw("duplicate id " + id);
        else f.order.push_back(id);
    } else if (isText(item["id"])) {
        f.failures.raw(place + ": malformed id \"" + id + "\"");
    }

    const std::string status = item["status"].asString();
    ++f.perStatus[status];
    if (isText(item["status"]) && std::find(kStatusWords.begin(), kStatusWords.end(), status) == kStatusWords.end())
        f.failures.raw(name + ": unknown status \"" + status + "\"");
    if (status == "superseded" && !isText(item["superseded_by"]))
        f.failures.raw(name + ": superseded without superseded_by");

    for (const auto& [field, value] : item.asObject())
        if (!kNamedFields.count(field)) ++f.unnamedFields[field];
}

// Runs last, when every id is known.
void checkParents(Findings& f) {
    for (const auto& id : f.order) {
        for (const auto& parent : f.parents[id])
            if (!f.parents.count(parent)) f.failures.raw(id + ": parent " + parent + " does not exist");
        if (leadsBack(f.parents, id)) f.failures.raw(id + ": parent chain leads back to it");
    }
}

}  // namespace

int runLedger(const Context& ctx) {
    std::string error;
    const auto ledger = readJson(pathOption(ctx, "--ledger", kLedgerPath), &error);
    if (!ledger) {
        std::cout << "research ledger: " << error << "\n";
        return kExitError;
    }
    Findings f;
    checkTopLevel(*ledger, f);
    const JsonArray& items = (*ledger)["features"].asArray();
    for (std::size_t i = 0; i < items.size(); ++i) checkItem(items[i], i + 1, f);
    checkParents(f);

    for (const auto& [field, count] : f.unnamedFields)
        std::cout << "note: " << count << (count == 1 ? " item has" : " items have") << " the field \"" << field
                  << "\", which the schema does not name\n";
    if (f.failures.count() > 0) return f.failures.finish();
    const EvidenceCounts& e = f.evidence;
    std::cout << "research ledger evidence: " << e.entries << " entries, " << e.withPointer << " with a pointer ("
              << e.paths << " paths, " << e.commits << " commits), " << e.textOnly << " text only\n";
    std::cout << "research ledger: OK, " << items.size() << " items (";
    for (const auto& word : kStatusWords)
        std::cout << (word == kStatusWords.front() ? "" : ", ") << word << " " << f.perStatus[word];
    std::cout << ")\n";
    return kExitOk;
}

// ---- planted cases ----

void selfTestLedger(Cases& cases, const Context&) {
    constexpr const char* kGood = R"({
      "schema": "midigenesis.paper.ledger.v1", "scope": "s", "baseline": "b", "current": null, "next_action": "n",
      "history": [],
      "features": [
        {"id": "RP-001", "title": "One", "acceptance": "a", "status": "done", "evidence": ["docs/one.md"]},
        {"id": "RP-002", "title": "Two", "acceptance": "a", "status": "pending", "evidence": [],
         "parent": "RP-001|RP-003", "mood": "x"},
        {"id": "RP-003", "title": "Three", "acceptance": "a", "status": "superseded", "evidence": [],
         "superseded_by": "RP-001"},
        {"id": "RP-1004", "title": "Four", "acceptance": "a", "status": "in_progress", "evidence": [], "parent": null}
      ]})";
    const std::string note = "note: 1 item has the field \"mood\", which the schema does not name";
    const std::string ok = "research ledger: OK, 4 items (pending 1, in_progress 1, done 1, superseded 1)";
    const std::string evidenceLine = "research ledger evidence: 1 entries, 1 with a pointer (1 paths, 0 commits), 0 text only";
    const std::vector<std::string> args = {"--part", "ledger"};

    // Each bad copy: the good ledger with one part of its text replaced.
    struct Planted {
        const char* name;
        const char* from;
        const char* to;
        std::vector<std::string> failures;
    };
    const std::vector<Planted> planted = {
        {"top-field-missing", "\"scope\": \"s\", ", "", {"top level: missing field scope"}},
        {"top-field-empty", "\"scope\": \"s\"", "\"scope\": \"\"",
         {"top level: field scope has the wrong type or is empty"}},
        {"history-no-list", "\"history\": []", "\"history\": \"none\"",
         {"top level: field history has the wrong type or is empty"}},
        {"current-number", "\"current\": null", "\"current\": 7",
         {"top level: field current has the wrong type or is empty"}},
        {"schema-unknown", "ledger.v1", "ledger.v9", {"top level: unknown schema \"midigenesis.paper.ledger.v9\""}},
        {"item-field-missing", "\"title\": \"One\", \"acceptance\": \"a\"", "\"title\": \"One\"",
         {"RP-001: missing field acceptance"}},
        {"item-field-empty", "\"title\": \"One\"", "\"title\": \"\"",
         {"RP-001: field title has the wrong type or is empty"}},
        {"item-field-type", "\"title\": \"One\"", "\"title\": 1", {"RP-001: field title has the wrong type or is empty"}},
        {"evidence-missing", ", \"evidence\": [\"docs/one.md\"]", "", {"RP-001: missing field evidence"}},
        {"evidence-no-list", "[\"docs/one.md\"]", "\"docs/one.md\"",
         {"RP-001: field evidence has the wrong type or is empty"}},
        {"evidence-no-texts", "[\"docs/one.md\"]", "[7]", {"RP-001: field evidence has the wrong type or is empty"}},
        {"parent-type", "\"parent\": null", "\"parent\": 3", {"RP-1004: field parent has the wrong type or is empty"}},
        {"id-missing", "\"id\": \"RP-1004\", ", "", {"item 4: missing field id"}},
        {"id-short", "RP-1004", "RP-14", {"item 4: malformed id \"RP-14\""}},
        {"id-letter", "RP-1004", "RP-1004b", {"item 4: malformed id \"RP-1004b\""}},
        {"id-twice", "RP-1004", "RP-002", {"duplicate id RP-002"}},
        {"status-unknown", "in_progress", "blocked", {"RP-1004: unknown status \"blocked\""}},
        {"parent-unknown", "RP-001|RP-003", "RP-001|RP-9999", {"RP-002: parent RP-9999 does not exist"}},
        {"parent-circle", "\"superseded_by\"", "\"parent\": \"RP-002\", \"superseded_by\"",
         {"RP-002: parent chain leads back to it", "RP-003: parent chain leads back to it"}},
        {"parent-itself", "RP-001|RP-003", "RP-002", {"RP-002: parent chain leads back to it"}},
        {"superseded-by-missing", "\"superseded_by\": \"RP-001\"", "\"note\": \"RP-001\"",
         {"RP-003: superseded without superseded_by"}},
        // MG-2149: free-text statuses (the AC-1 fail case: a checker that accepts them)
        {"status-free-text-remark", "in_progress", "done (partial)", {"RP-1004: unknown status \"done (partial)\""}},
        {"status-free-text-case", "in_progress", "Done", {"RP-1004: unknown status \"Done\""}},
        {"status-free-text-space", "in_progress", " done", {"RP-1004: unknown status \" done\""}},
        {"status-free-text-note", "in_progress", "done; see notes", {"RP-1004: unknown status \"done; see notes\""}},
        {"status-free-text-sentence", "in_progress", "finished the work",
         {"RP-1004: unknown status \"finished the work\""}},
        // MG-2149: evidence pointers written wrongly
        {"evidence-drive", "docs/one.md", "C:/x/y.md", {"RP-001: evidence pointer \"C:/x/y.md\" is absolute"}},
        {"evidence-root", "docs/one.md", "/home/x.md", {"RP-001: evidence pointer \"/home/x.md\" is absolute"}},
        {"evidence-backslash", "docs/one.md", "docs\\\\lab\\\\x.md",
         {"RP-001: evidence pointer \"docs\\lab\\x.md\" is written with a backslash"}},
        {"evidence-parent", "docs/one.md", "../out/x.md",
         {"RP-001: evidence pointer \"../out/x.md\" is outside the repository"}},
        {"evidence-line-zero", "docs/one.md", "docs/one.md:0", {"RP-001: evidence pointer \"docs/one.md:0\" is line 0"}},
    };
    {
        TempTree tree("research_ledger");
        tree.write(kLedgerPath, kGood);
        expectOutput(cases, "ledger/good", tree, args, kExitOk, {note, evidenceLine, ok});
        tree.write("moved/research-ledger.json", kGood);
        tree.remove(kLedgerPath);
        expectOutput(cases, "ledger/moved", tree, {"--part", "ledger", "--ledger", "moved/research-ledger.json"},
                     kExitOk, {note, evidenceLine, ok});
    }
    const auto replaced = [](std::string text, std::string_view from, std::string_view to) {
        const auto at = text.find(from);
        return at == std::string::npos ? std::string() : text.replace(at, from.size(), to);
    };
    for (const auto& p : planted) {
        TempTree tree("research_ledger");
        tree.write(kLedgerPath, replaced(kGood, p.from, p.to));
        std::vector<std::string> lines = {note};
        lines.insert(lines.end(), p.failures.begin(), p.failures.end());
        expectOutput(cases, std::string("ledger/") + p.name, tree, args, kExitDefects, lines);
    }
    {
        // MG-2149: every pointer kind, prose-only evidence, and number or capital-only forms that are not paths
        TempTree tree("research_ledger");
        tree.write(kLedgerPath, replaced(kGood, "[\"docs/one.md\"]", R"(["docs/lab/paper/scope.md",
            "docs/lab/paper/evidence/literature/", "tools/x.cpp:12", "tools/x.cpp:12-30", "docs/guide.md#install",
            "a64938929", "research/paper", "https://doi.org/10.1000/x",
            "review-{a,b}.json, exp/posthoc_*.py", "checklists 16/16 + 23/23, grades A/B/C/D"])"));
        expectOutput(cases, "ledger/evidence-kinds", tree, args, kExitOk,
                     {note, "research ledger evidence: 10 entries, 9 with a pointer (9 paths, 1 commits), 1 text only", ok});
    }
    {
        TempTree tree("research_ledger");
        std::string text = replaced(kGood, "in_progress", "blocked");
        text = replaced(text, "RP-001|RP-003", "RP-9999");
        text = replaced(text, "\"title\": \"One\", ", "");
        tree.write(kLedgerPath, text);
        expectOutput(cases, "ledger/three-mistakes", tree, args, kExitDefects,
                     {note, "RP-001: missing field title", "RP-1004: unknown status \"blocked\"",
                      "RP-002: parent RP-9999 does not exist"});
    }
    {
        TempTree tree("research_ledger");
        tree.write(kLedgerPath, R"({"schema": "midigenesis.paper.ledger.v1", "scope": "s", "baseline": "b",
            "current": null, "next_action": "n", "history": [], "features": []})");
        expectOutput(cases, "ledger/no-items", tree, args, kExitDefects, {"top level: no items"});
    }
    {
        TempTree tree("research_ledger");
        expectUnreadable(cases, "ledger/missing-file", tree, args, "research ledger: cannot read ");
        tree.write(kLedgerPath, std::string(kGood).substr(0, 200));
        expectUnreadable(cases, "ledger/broken-json", tree, args, "research ledger: malformed JSON in ");
    }
}

}  // namespace mg::repo_check::research
