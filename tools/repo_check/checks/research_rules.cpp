// The part `rules` of research-records (MG-3445, governance.research_rules_sources): every file of the research rules
// folder is named after an existing research item, and the source notes in it are well written and name existing items.
// A source note is a line that starts with `From:`, or with `source` and a research id. Text in backquotes and in code
// blocks is ignored. Other kinds of ids in a note (R-IDEA-..., row numbers) are not looked up.
#include <algorithm>
#include <iostream>

#include "research_records.h"

namespace mg::repo_check::research {
namespace {

constexpr const char* kRulesDir = "docs/lab/paper/rules";

bool startsWith(std::string_view text, std::string_view start) { return text.substr(0, start.size()) == start; }
bool isLetterOrDigit(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

// The line without the text between single backquotes; the backquotes stay.
std::string withoutQuotedCode(const std::string& line) {
    std::string out;
    std::size_t at = 0;
    while (at < line.size()) {
        const std::size_t open = line.find('`', at);
        const std::size_t close = open == std::string::npos ? open : line.find('`', open + 1);
        if (close == std::string::npos) break;
        out += line.substr(at, open - at) + "``";
        at = close + 1;
    }
    return out + line.substr(at);
}

// The line without leading spaces and one list mark.
std::string withoutListMark(const std::string& line) {
    const std::string text = trim(line);
    return startsWith(text, "- ") || startsWith(text, "* ") ? trim(text.substr(2)) : text;
}

bool isDigit(char c) { return c >= '0' && c <= '9'; }

// True for "RP-331" and for the ways it gets misspelled: "RP331", "rp-331".
bool startsLikeResearchId(std::string_view text) {
    if (asciiLower(text.substr(0, 2)) != "rp") return false;
    const std::size_t digit = text.size() > 2 && text[2] == '-' ? 3 : 2;
    return startsWith(text, "RP-") || (digit < text.size() && isDigit(text[digit]));
}

// What follows the word "source" when the line is a note: an optional colon and spaces, then a research id, also a
// misspelled one. A number without "RP" counts after a colon, or when nothing else follows. Empty for prose.
std::string afterSourceWord(const std::string& text) {
    constexpr std::string_view kWord = "source";
    if (!startsWith(asciiLower(text), kWord)) return {};
    const std::string rest = text.substr(kWord.size());
    const std::size_t start = rest.find_first_not_of(": \t");
    if (start == std::string::npos) return {};
    const std::string id = rest.substr(start);
    const bool isNumber = isDigit(id[0]) && (startsWith(trim(rest), ":") || std::all_of(id.begin(), id.end(), isDigit));
    return isNumber || startsLikeResearchId(id) ? rest : std::string();
}

struct Findings {
    Reporter failures;
    int notes = 0;
};

void checkIds(const std::string& note, const std::set<std::string>& ledgerIds, const std::string& file, int line,
              Findings& f) {
    for (std::size_t at = 0; at < note.size(); ++at) {
        if (at > 0 && isLetterOrDigit(note[at - 1])) continue;  // inside a word
        const std::string_view rest = std::string_view(note).substr(at);
        if (!startsLikeResearchId(rest)) continue;
        if (!startsWith(rest, "RP-")) {
            const std::string word(rest.substr(0, rest.find_first_of(" ,;:.()")));
            f.failures.defect(file, line, "malformed research id \"" + word + "\"");
            continue;
        }
        const IdText id = readId(rest);
        if (!id.wellFormed) f.failures.defect(file, line, "malformed research id \"" + id.text + "\"");
        else if (!ledgerIds.count(id.text)) f.failures.defect(file, line, id.text + " is not in the research ledger");
    }
}

void checkFileName(const fs::path& path, const std::set<std::string>& ledgerIds, const std::string& file,
                   Findings& f) {
    const std::string name = utf8(path.filename());
    const IdText id = startsWith(name, "RP-") ? readId(name) : IdText{};
    if (!id.wellFormed || name[id.text.size()] != '-')
        f.failures.defect(file, 0, "file name does not start with a research id and \"-\"");
    else if (!ledgerIds.count(id.text))
        f.failures.defect(file, 0, "file name: " + id.text + " is not in the research ledger");
}

void checkText(const std::string& text, const std::set<std::string>& ledgerIds, const std::string& file, Findings& f) {
    bool inCodeBlock = false;
    int number = 0;
    for (const auto& line : splitLines(text)) {
        ++number;
        if (startsWith(trim(line), "```")) {
            inCodeBlock = !inCodeBlock;
            continue;
        }
        if (inCodeBlock) continue;
        const std::string note = withoutListMark(withoutQuotedCode(line));
        const std::string source = afterSourceWord(note);
        const bool isFrom = startsWith(asciiLower(note), "from:");
        if (!isFrom && source.empty()) continue;
        ++f.notes;
        if (isFrom && trim(note.substr(5)).empty()) f.failures.defect(file, number, "empty From note");
        if (!isFrom && !startsWith(source, ": RP-")) {
            f.failures.defect(file, number, "malformed source note, expected \"source: RP-NNN\"");
            if (source.find("RP-") == std::string::npos) continue;  // no id that could be looked up
        }
        checkIds(note, ledgerIds, file, number, f);
    }
}

}  // namespace

int runRules(const Context& ctx) {
    const auto stop = [](const std::string& why) {
        std::cout << "research rules: " << why << "\n";
        return kExitError;
    };
    std::set<std::string> ledgerIds;
    std::string error;
    if (!readLedgerIds(ctx, &ledgerIds, &error)) return stop(error);

    const fs::path folder = pathOption(ctx, "--rules-dir", kRulesDir);
    std::error_code ec;
    const bool exists = fs::is_directory(folder, ec);
    if (!exists && !optionValue(ctx, "--rules-dir").empty()) return stop("no folder " + optionValue(ctx, "--rules-dir"));
    std::vector<fs::path> files;
    if (exists) {
        for (fs::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec))
            if (it->is_regular_file() && pySuffix(utf8(it->path())) == ".md") files.push_back(it->path());
        if (ec) return stop("cannot list " + utf8(folder));
    }
    std::sort(files.begin(), files.end());

    Findings f;
    for (const auto& path : files) {
        const std::string file = relPosix(ctx.root, path);
        const auto text = readText(path);
        if (!text) return stop("cannot read " + file);
        checkFileName(path, ledgerIds, file, f);
        checkText(*text, ledgerIds, file, f);
    }
    if (f.failures.count() > 0) return f.failures.finish();
    std::cout << "research rules: OK, " << files.size() << " rules files, ";
    if (files.empty()) std::cout << "nothing to check\n";
    else std::cout << f.notes << " source notes\n";
    return kExitOk;
}

// ---- planted cases ----

void selfTestRules(Cases& cases, const Context&) {
    const std::vector<std::string> args = {"--part", "rules"};
    const std::string folder = std::string(kRulesDir) + "/";
    const std::string good = folder + "RP-331-topic.md";
    const std::string nothing = "research rules: OK, 0 rules files, nothing to check";
    {
        TempTree tree("research_rules");
        plantLedger(tree, {"RP-331", "RP-372"});
        expectOutput(cases, "rules/no-folder", tree, args, kExitOk, {nothing});
        tree.write(folder + "table.tsv", "source RP-12\n");
        expectOutput(cases, "rules/no-files", tree, args, kExitOk, {nothing});
        expectOutput(cases, "rules/named-folder-missing", tree, {"--part", "rules", "--rules-dir", "elsewhere"},
                     kExitError, {"research rules: no folder elsewhere"});
        tree.write(good,
                   "# Rules\n"
                   "From: RP-331 (16 rows), R-IDEA-4131\n"
                   "From: RP-372:i41684.\n"
                   "From: rows 26, 32\n"
                   "  - source: RP-331\n"
                   "* Source: RP-372\n"
                   "`source: RP-NNN` is the form; not `source RP-12`.\n"
                   "```\nsource: RP-NNN\nFrom:\n```\n"
                   "Source texts are kept. Sources RP-12 is prose.\n"
                   "Source 2 of the table is prose, and so is \"source: the table\".\n"
                   "Source: the table\n");
        tree.write(folder + "RP-372-no-notes.md", "# Conventions\n");
        expectOutput(cases, "rules/good", tree, args, kExitOk, {"research rules: OK, 2 rules files, 5 source notes"});
    }
    struct Planted {
        const char* name;
        std::string file;
        const char* text;
        std::vector<std::string> failures;
    };
    const std::vector<Planted> planted = {
        {"no-colon", good, "# T\nsource RP-331\n", {good + ":2 malformed source note, expected \"source: RP-NNN\""}},
        {"no-hyphen", good, "source: RP331\n", {good + ":1 malformed source note, expected \"source: RP-NNN\""}},
        {"small-letters", good, "source rp-331\n", {good + ":1 malformed source note, expected \"source: RP-NNN\""}},
        {"number-only", good, "source: 331 (16 rows)\n",
         {good + ":1 malformed source note, expected \"source: RP-NNN\""}},
        {"number-no-colon", good, "Source 331\n", {good + ":1 malformed source note, expected \"source: RP-NNN\""}},
        {"from-misspelled", good, "From: RP331, rp-372 (2 rows)\n",
         {good + ":1 malformed research id \"RP331\"", good + ":1 malformed research id \"rp-372\""}},
        {"source-unknown", good, "source: RP-99999\n", {good + ":1 RP-99999 is not in the research ledger"}},
        {"from-unknown", good, "From: RP-99999\n", {good + ":1 RP-99999 is not in the research ledger"}},
        {"from-small-letters", good, "from: RP-99999\n", {good + ":1 RP-99999 is not in the research ledger"}},
        {"source-two-ids", good, "source: RP-331, RP-99999\n", {good + ":1 RP-99999 is not in the research ledger"}},
        {"id-short", good, "From: RP-12\n", {good + ":1 malformed research id \"RP-12\""}},
        {"id-letter", good, "From: RP-33l\n", {good + ":1 malformed research id \"RP-33l\""}},
        {"from-empty", good, "From:\n", {good + ":1 empty From note"}},
        {"file-unknown", folder + "RP-99999-topic.md", "# T\n",
         {folder + "RP-99999-topic.md:0 file name: RP-99999 is not in the research ledger"}},
        {"file-no-id", folder + "topic.md", "# T\n",
         {folder + "topic.md:0 file name does not start with a research id and \"-\""}},
        {"two-lines", good, "source RP-331\n\nFrom: RP-331, RP-9999\n",
         {good + ":1 malformed source note, expected \"source: RP-NNN\"",
          good + ":3 RP-9999 is not in the research ledger"}},
    };
    for (const auto& p : planted) {
        TempTree tree("research_rules");
        plantLedger(tree, {"RP-331", "RP-372"});
        tree.write(p.file, p.text);
        std::vector<std::string> lines;
        for (const auto& failure : p.failures) lines.push_back("DEFECT " + failure);
        expectOutput(cases, std::string("rules/") + p.name, tree, args, kExitDefects, lines);
    }
}

}  // namespace mg::repo_check::research
