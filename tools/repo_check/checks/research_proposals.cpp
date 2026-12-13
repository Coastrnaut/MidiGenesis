// The part `proposals` of research-records (MG-3447): wording proposals in the review
// files (review*.json) beside the claim records. A proposal names a place, the new text and mostly the old text.
// Without a file name the form of every committed proposal is checked. With --proposal <file> the old text of each
// proposal of that file is also looked up, word for word, in the claim record or argument node it names; that is done
// before a proposal is applied, because the old text of an applied proposal is rightly gone. Recounting the numbers of
// a new wording stays a step for people.
// The review files are on branch research/paper only, so research runs this part there by hand:
//   mg_repo_check research-records --part proposals --root <research checkout> [--proposal <review file>]
// Its planted cases run in governance.research_records_selftest.
#include <algorithm>
#include <iostream>

#include "research_records.h"

namespace mg::repo_check::research {
namespace {

constexpr const char* kNodeDir = "docs/lab/paper/argument-nodes";

struct Proposal {
    std::string place;     // the field `field` or `path`; empty when there is none
    std::string position;  // where the entry stands in the review file, such as "issues[3]"
    Json oldText;          // `replace`
    Json newText;          // `with`
    bool hasOldText = false;
    std::vector<std::string> unknownFields;
};

bool isText(const Json& value) { return value.isString() && !trim(value.asString()).empty(); }

std::string placeOf(const Json& entry) {
    for (const char* field : {"field", "path"})
        if (isText(entry[field])) return entry[field].asString();
    return {};
}

// The fields of a proposal. Another field is an error, because it may be a misspelled `replace`.
const std::set<std::string> kProposalFields = {"field", "path", "id", "issue", "also", "replace", "with"};

// Finds the proposals at any depth: every entry with `replace` or `with`.
void collect(const Json& value, const std::string& position, std::vector<Proposal>& out) {
    if (value.contains("replace") || value.contains("with")) {
        Proposal p{placeOf(value), position, value["replace"], value["with"], value.contains("replace"), {}};
        for (const auto& [name, child] : value.asObject())
            if (!kProposalFields.count(name)) p.unknownFields.push_back(name);
        out.push_back(std::move(p));
    }
    for (const auto& [name, child] : value.asObject()) collect(child, position.empty() ? name : position + "." + name, out);
    const JsonArray& list = value.asArray();
    for (std::size_t i = 0; i < list.size(); ++i) collect(list[i], position + "[" + std::to_string(i) + "]", out);
}

// The first claim id in a text ("C" and two digits, not part of a longer word or number), or an empty text.
std::string firstClaimId(const std::string& text) {
    const auto isDigit = [](char c) { return c >= '0' && c <= '9'; };
    const auto isWord = [&](char c) { return isDigit(c) || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); };
    for (std::size_t i = 0; i + 2 < text.size(); ++i) {
        if (text[i] != 'C' || !isDigit(text[i + 1]) || !isDigit(text[i + 2])) continue;
        if (i > 0 && isWord(text[i - 1])) continue;
        if (i + 3 < text.size() && isWord(text[i + 3])) continue;
        return text.substr(i, 3);
    }
    return {};
}

struct Target {
    std::string path;  // empty when the place and the file name give none
    bool isClaimRecord = false;
};

// The argument node when the place names one, else the claim record of the first claim id in the place, else of the
// claim id in the review file's name.
Target targetOf(const std::string& place, const std::string& reviewName, const std::string& literatureDir) {
    constexpr std::string_view kNodes = "argument-nodes/";
    const std::size_t node = place.find(kNodes);
    if (node != std::string::npos) {
        const std::string afterNodes = place.substr(node + kNodes.size());
        const std::string claim = firstClaimId(afterNodes);
        if (!claim.empty() && afterNodes.compare(0, claim.size(), claim) == 0)
            return {std::string(kNodeDir) + "/" + claim + ".md", false};
    }
    std::string claim = firstClaimId(place);
    if (claim.empty()) claim = firstClaimId(reviewName);
    if (claim.empty()) return {};
    return {literatureDir + "/" + claim + ".json", true};
}

int countIn(const std::string& text, const std::string& wanted) {
    int count = 0;
    for (std::size_t at = text.find(wanted); at != std::string::npos; at = text.find(wanted, at + wanted.size())) ++count;
    return count;
}

std::string withPlainLineEnds(std::string text) {
    text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
    return text;
}

// The texts a proposal can replace: every text value of a claim record, or the whole argument node.
void addTexts(const Json& value, std::vector<std::string>& texts) {
    if (value.isString()) texts.push_back(withPlainLineEnds(value.asString()));
    for (const auto& child : value.asArray()) addTexts(child, texts);
    for (const auto& [name, child] : value.asObject()) addTexts(child, texts);
}

bool readTexts(const fs::path& path, bool isClaimRecord, std::vector<std::string>* texts, std::string* error) {
    if (isClaimRecord) {
        const auto record = readJson(path, error);
        if (record) addTexts(*record, *texts);
        return record.has_value();
    }
    const auto text = readText(path);
    if (text) texts->push_back(withPlainLineEnds(*text));
    else *error = "cannot read " + utf8(path.filename());
    return text.has_value();
}

int countIn(const std::vector<std::string>& texts, const std::string& wanted) {
    int count = 0;
    for (const auto& text : texts) count += countIn(text, withPlainLineEnds(wanted));
    return count;
}

// One run: what was found in all review files read.
struct Session {
    const Context& ctx;
    std::string literatureDir;  // as given, or the default
    Reporter failures;
    std::size_t proposals = 0;
    std::size_t oldTextsFound = 0;
    std::size_t additions = 0;  // proposals without an old text
};

// What is wrong with the texts of a proposal (spec FR-002).
std::vector<std::string> formProblems(const Proposal& p) {
    std::vector<std::string> problems;
    const bool newOk = isText(p.newText), oldOk = !p.hasOldText || isText(p.oldText);
    for (const auto& field : p.unknownFields) problems.push_back("unknown field \"" + field + "\"");
    if (p.place.empty()) problems.push_back("no place (field or path)");
    if (!newOk) problems.push_back("new text is empty");
    if (!oldOk) problems.push_back("old text is empty");
    if (newOk && p.hasOldText && p.oldText == p.newText) problems.push_back("old and new text are the same");
    return problems;
}

// Looks one old text up in its target. False when the target cannot be read.
bool lookUp(const Proposal& p, const Target& target, const std::string& name, Session& session, std::string* error) {
    std::vector<std::string> texts;
    if (!readTexts(session.ctx.root / pathFromUtf8(target.path), target.isClaimRecord, &texts, error)) return false;
    const int found = countIn(texts, p.oldText.asString());
    if (found == 0) {
        const bool applied = countIn(texts, p.newText.asString()) > 0;
        session.failures.raw(name + "old text not found in " + target.path + (applied ? "; the new text is already there" : ""));
        return true;
    }
    ++session.oldTextsFound;
    if (found > 1)
        std::cout << "note: " << name.substr(std::string_view("DEFECT ").size()) << "old text found " << found
                  << " times in " << target.path << "\n";
    return true;
}

// Checks every proposal of one review file. False when a file cannot be read.
bool checkReview(const fs::path& path, bool withTexts, Session& session, std::string* error) {
    const auto review = readJson(path, error);
    if (!review) return false;
    std::vector<Proposal> proposals;
    collect(*review, {}, proposals);
    session.proposals += proposals.size();
    const std::string file = relPosix(session.ctx.root, path);
    for (const auto& p : proposals) {
        if (!p.hasOldText) ++session.additions;
        const std::string name = "DEFECT " + file + " " + (p.place.empty() ? p.position : p.place) + ": ";
        const std::vector<std::string> problems = formProblems(p);
        for (const auto& problem : problems) session.failures.raw(name + problem);
        if (p.place.empty()) continue;

        const Target target = targetOf(p.place, utf8(path.filename()), session.literatureDir);
        std::error_code ec;
        if (target.path.empty()) session.failures.raw(name + "no target file for this place");
        else if (!fs::is_regular_file(session.ctx.root / pathFromUtf8(target.path), ec))
            session.failures.raw(name + "target file " + target.path + " does not exist");
        else if (withTexts && p.hasOldText && problems.empty() && !lookUp(p, target, name, session, error)) return false;
    }
    return true;
}

int stop(const std::string& why) {
    std::cout << "research proposals: " << why << "\n";
    return kExitError;
}

int checkNamedReview(const std::string& file, Session& session) {
    std::string error;
    if (!checkReview(pathOption(session.ctx, "--proposal", {}), true, session, &error)) return stop(error);
    if (session.proposals == 0) return stop(file + " holds no proposal");
    if (session.failures.count() > 0) return session.failures.finish();
    std::cout << "research proposals: OK, " << session.oldTextsFound << " old texts found, " << session.additions
              << " additions without old text\n";
    return kExitOk;
}

int checkAllReviews(Session& session) {
    std::vector<fs::path> files;
    std::error_code ec;
    const fs::path folder = session.ctx.root / pathFromUtf8(session.literatureDir);
    for (fs::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = utf8(it->path().filename());
        if (name.rfind("review", 0) == 0 && pySuffix(name) == ".json") files.push_back(it->path());
    }
    if (ec) return stop("cannot list " + session.literatureDir + kLiteratureHome);
    if (files.empty()) return stop("no review files in " + session.literatureDir);
    std::sort(files.begin(), files.end());

    std::size_t filesWithProposals = 0;
    for (const auto& path : files) {
        const std::size_t before = session.proposals;
        std::string error;
        if (!checkReview(path, false, session, &error)) return stop(error);
        if (session.proposals > before) ++filesWithProposals;
    }
    if (session.proposals == 0)
        return stop("no proposal in " + std::to_string(files.size()) + " review files; nothing was checked");
    if (session.failures.count() > 0) return session.failures.finish();
    std::cout << "research proposals: OK, " << filesWithProposals << " of " << files.size() << " review files hold "
              << session.proposals << " proposals\n";
    return kExitOk;
}

}  // namespace

int runProposals(const Context& ctx) {
    const std::string folder = optionValue(ctx, "--literature-dir");
    Session session{ctx, folder.empty() ? kLiteratureDir : folder, {}};
    const std::string named = optionValue(ctx, "--proposal");
    return named.empty() ? checkAllReviews(session) : checkNamedReview(named, session);
}

// ---- planted cases ----

void selfTestProposals(Cases& cases, const Context&) {
    const std::string dir = std::string(kLiteratureDir) + "/";
    const std::string record = dir + "C01.json", node = std::string(kNodeDir) + "/C01.md";
    const std::string review = dir + "review-C01.json";
    const std::vector<std::string> formArgs = {"--part", "proposals"};
    const std::vector<std::string> textArgs = {"--part", "proposals", "--proposal", review};
    TempTree tree("research_proposals");
    tree.write(record, R"({"gaps": "Say \"maybe\"\nhere.", "reasons": [{"id": "C01-R1", "argument_note": "Old wording."}],
                           "wording": ["twice", "and twice"]})");
    tree.write(node, "# Node\r\n\r\nWarrant: the plan\r\nholds.\r\n");

    // User Story 1: the old texts of one named review file.
    struct Looked {
        const char* name;
        const char* proposal;
        int exit;
        std::string line;
        std::string note;
    };
    const std::string ok = "research proposals: OK, 1 old texts found, 0 additions without old text";
    const std::string defect = "DEFECT " + review + " ";
    const std::vector<Looked> looked = {
        {"record", R"({"field": "reasons[C01-R1].argument_note", "replace": "Old wording", "with": "New"})", kExitOk, ok, ""},
        {"record-quote-and-line", R"({"path": "lit/C01.json gaps", "replace": "\"maybe\"\nhere", "with": "New"})", kExitOk,
         ok, ""},
        {"record-from-file-name", R"({"field": "gaps", "replace": "maybe", "with": "New"})", kExitOk, ok, ""},
        {"node", R"({"field": "argument-nodes/C01.md Warrant", "replace": "the plan\nholds", "with": "New"})", kExitOk, ok,
         ""},
        {"absent", R"({"field": "gaps", "replace": "never said", "with": "New"})", kExitDefects,
         defect + "gaps: old text not found in " + record, ""},
        {"absent-in-node", R"({"field": "argument-nodes/C01.md", "replace": "Old wording", "with": "New"})", kExitDefects,
         defect + "argument-nodes/C01.md: old text not found in " + node, ""},
        {"applied", R"({"field": "gaps", "replace": "never said", "with": "Old wording"})", kExitDefects,
         defect + "gaps: old text not found in " + record + "; the new text is already there", ""},
        {"twice", R"({"field": "wording", "replace": "twice", "with": "New"})", kExitOk, ok,
         "note: " + review + " wording: old text found 2 times in " + record},
        {"addition", R"J({"field": "gaps (append)", "with": "New"})J", kExitOk,
         "research proposals: OK, 0 old texts found, 1 additions without old text", ""},
        {"no-proposal", R"({"issue": "no texts", "field": "gaps"})", kExitError,
         "research proposals: " + review + " holds no proposal", ""},
    };
    for (const auto& c : looked) {
        tree.write(review, std::string("{\"issues\": [") + c.proposal + "]}");
        std::vector<std::string> lines;
        if (!c.note.empty()) lines.push_back(c.note);
        lines.push_back(c.line);
        expectOutput(cases, std::string("proposals/") + c.name, tree, textArgs, c.exit, lines);
    }

    // User Story 2: the form of every committed proposal. Old texts are not looked up.
    struct Form {
        const char* name;
        const char* proposal;
        std::vector<std::string> failures;
    };
    const std::vector<Form> forms = {
        {"no-place", R"({"replace": "a", "with": "b"})", {"issues[0]: no place (field or path)"}},
        {"addition-no-place", R"({"with": "b"})", {"issues[0]: no place (field or path)"}},
        {"replace-misspelled", R"({"field": "gaps", "repalce": "a", "with": "b"})", {"gaps: unknown field \"repalce\""}},
        {"with-misspelled", R"({"field": "gaps", "replace": "a", "wiht": "b"})",
         {"gaps: unknown field \"wiht\"", "gaps: new text is empty"}},
        {"new-empty", R"({"field": "gaps", "replace": "a", "with": ""})", {"gaps: new text is empty"}},
        {"new-missing", R"({"field": "gaps", "replace": "a"})", {"gaps: new text is empty"}},
        {"old-empty", R"({"field": "gaps", "replace": "", "with": "b"})", {"gaps: old text is empty"}},
        {"same", R"({"field": "gaps", "replace": "a", "with": "a"})", {"gaps: old and new text are the same"}},
        {"target-missing", R"({"field": "C07 gaps", "replace": "a", "with": "b"})",
         {"C07 gaps: target file " + dir + "C07.json does not exist"}},
        {"node-missing", R"({"field": "argument-nodes/C07.md", "replace": "a", "with": "b"})",
         {"argument-nodes/C07.md: target file " + std::string(kNodeDir) + "/C07.md does not exist"}},
    };
    const std::string unnamed = dir + "review-second.json";  // no claim id in its name
    tree.write(unnamed, R"({"verdict": "fine"})");
    for (const auto& c : forms) {
        tree.write(review, std::string("{\"issues\": [") + c.proposal + "]}");
        std::vector<std::string> lines;
        for (const auto& failure : c.failures) lines.push_back(defect + failure);
        expectOutput(cases, std::string("proposals/form-") + c.name, tree, formArgs, kExitDefects, lines);
    }
    tree.write(review, R"({"issues": [{"field": "gaps", "replace": "never said", "with": "b"},
                                      {"deeper": {"path": "gaps", "with": "c"}}]})");
    expectOutput(cases, "proposals/form-good", tree, formArgs, kExitOk,
                 {"research proposals: OK, 1 of 2 review files hold 2 proposals"});

    tree.write(review, R"({"verdict": "fine"})");
    expectOutput(cases, "proposals/form-nothing-checked", tree, formArgs, kExitError,
                 {"research proposals: no proposal in 2 review files; nothing was checked"});
    tree.write(unnamed, R"([{"field": "gaps", "replace": "a", "with": "b"}])");
    expectOutput(cases, "proposals/form-no-claim", tree, formArgs, kExitDefects,
                 {"DEFECT " + unnamed + " gaps: no target file for this place"});
    tree.write(unnamed, "{\"issues\": [");
    expectUnreadable(cases, "proposals/broken-json", tree, formArgs, "research proposals: malformed JSON in ");
    tree.remove(review);
    expectUnreadable(cases, "proposals/named-file-missing", tree, textArgs, "research proposals: cannot read ");
    TempTree noFolder("research_proposals");
    noFolder.write(node, "# Node\n");
    expectUnreadable(cases, "proposals/no-folder", noFolder, formArgs,
                     std::string("research proposals: cannot list ") + kLiteratureDir + kLiteratureHome);
}

}  // namespace mg::repo_check::research
