// research-records (MG-3444): read-only checks of research's own records, one part per kind of record.
//   mg_repo_check research-records --part <part> [options of the part] [--root DIR]
//   mg_repo_check research-records --self-test      (the planted cases of every part)
// ledger     the shape of the research ledger: fields, ids, status words, parents [--ledger FILE]
// rules      file names and source notes of the research rules files [--rules-dir FOLDER] [--ledger FILE]
// registers  conventions of the claim records and screening files, against known old breaks
//            [--literature-dir FOLDER] [--matrix FILE] [--known FILE] [--print-counts]
// proposals  wording proposals of the review files [--proposal REVIEW-FILE] [--literature-dir FOLDER]
// Exit 0 passed, 1 findings, 2 an unknown part or option, or a file that cannot be read. No part changes a file.
#include "research_records.h"

#include <algorithm>
#include <iostream>

namespace mg::repo_check::research {
namespace {

const std::vector<Part>& parts() {
    static const std::vector<Part> list = {
        {"ledger", {"--ledger"}, {}, runLedger, selfTestLedger},
        {"rules", {"--rules-dir", "--ledger"}, {}, runRules, selfTestRules},
        {"registers", {"--literature-dir", "--matrix", "--known"}, {"--print-counts"}, runRegisters, selfTestRegisters},
        {"proposals", {"--proposal", "--literature-dir"}, {}, runProposals, selfTestProposals},
    };
    return list;
}

bool isDigit(char c) { return c >= '0' && c <= '9'; }
bool isLetter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
bool holds(const std::vector<std::string>& list, const std::string& text) {
    return std::find(list.begin(), list.end(), text) != list.end();
}

int usageError(const std::string& why) {
    std::cout << "research-records: " << why << "; parts:";
    for (const auto& p : parts()) std::cout << " " << p.name;
    std::cout << "\n";
    return kExitError;
}

void selfTest(Cases& cases, const Context& ctx) {
    {
        TempTree tree("research_usage");
        const std::string known = "; parts:" + [] {
            std::string names;
            for (const auto& p : parts()) names += " " + p.name;
            return names;
        }();
        expectOutput(cases, "usage/no-part", tree, {}, kExitError, {"research-records: --part is missing" + known});
        expectOutput(cases, "usage/unknown-part", tree, {"--part", "songs"}, kExitError,
                     {"research-records: unknown part \"songs\"" + known});
        expectOutput(cases, "usage/unknown-option", tree, {"--part", "ledger", "--leger", "x"}, kExitError,
                     {"research-records: part ledger has no option \"--leger\"" + known});
        expectOutput(cases, "usage/no-value", tree, {"--part", "ledger", "--ledger"}, kExitError,
                     {"research-records: --ledger needs a value" + known});
    }
    for (const auto& p : parts()) p.selfTest(cases, ctx);
}

}  // namespace

fs::path pathOption(const Context& ctx, std::string_view option, std::string_view fallback) {
    const std::string given = optionValue(ctx, option);
    const fs::path path = pathFromUtf8(given.empty() ? fallback : std::string_view(given));
    return path.is_absolute() ? path : ctx.root / path;
}

IdText readId(std::string_view textFromRp) {
    constexpr std::size_t kPrefix = 3;  // "RP-"
    std::size_t digits = kPrefix;
    while (digits < textFromRp.size() && isDigit(textFromRp[digits])) ++digits;
    std::size_t end = digits;
    while (end < textFromRp.size() && (isLetter(textFromRp[end]) || isDigit(textFromRp[end]))) ++end;
    return {std::string(textFromRp.substr(0, end)), digits - kPrefix >= 3 && end == digits};
}

bool isResearchId(std::string_view text) {
    if (text.substr(0, 3) != "RP-") return false;
    const IdText id = readId(text);
    return id.wellFormed && id.text.size() == text.size();
}

bool readLedgerIds(const Context& ctx, std::set<std::string>* ids, std::string* error) {
    const auto ledger = readJson(pathOption(ctx, "--ledger", kLedgerPath), error);
    if (!ledger) return false;
    for (const auto& item : (*ledger)["features"].asArray()) ids->insert(item["id"].asString());
    if (!ids->empty()) return true;
    *error = "the research ledger holds no items";
    return false;
}

int run(const Context& ctx) {
    const std::string name = optionValue(ctx, "--part");
    if (name.empty()) return usageError("--part is missing");
    const auto part = std::find_if(parts().begin(), parts().end(), [&](const Part& p) { return p.name == name; });
    if (part == parts().end()) return usageError("unknown part \"" + name + "\"");
    for (std::size_t i = 0; i < ctx.args.size(); ++i) {
        const std::string& arg = ctx.args[i];
        if (holds(part->flags, arg)) continue;
        if (arg != "--part" && !holds(part->valueOptions, arg))
            return usageError("part " + name + " has no option \"" + arg + "\"");
        if (++i == ctx.args.size()) return usageError(arg + " needs a value");
    }
    return part->run(ctx);
}

void plantLedger(const TempTree& tree, const std::vector<std::string>& ids) {
    JsonArray items;
    for (const auto& id : ids) items.push_back(Json(JsonObject{{"id", Json(id)}}));
    tree.write(kLedgerPath, Json(JsonObject{{"features", Json(std::move(items))}}).dump());
}

static Outcome runPlanted(const TempTree& tree, const std::vector<std::string>& args) {
    Context planted;
    planted.root = tree.root();
    planted.args = args;
    return runCaptured(&run, planted);
}

static std::string shown(const Outcome& got) {
    std::string text = "; got exit " + std::to_string(got.exit) + " and";
    for (const auto& line : got.lines) text += "\n    " + line;
    return text;
}

void expectOutput(Cases& cases, const std::string& name, const TempTree& tree, const std::vector<std::string>& args,
                  int exit, const std::vector<std::string>& lines) {
    const Outcome got = runPlanted(tree, args);
    std::string wanted = "expected exit " + std::to_string(exit) + " and";
    for (const auto& line : lines) wanted += "\n    " + line;
    cases.expect(name, got.exit == exit && got.lines == lines, wanted + shown(got));
}

void expectUnreadable(Cases& cases, const std::string& name, const TempTree& tree, const std::vector<std::string>& args,
                      const std::string& start) {
    const Outcome got = runPlanted(tree, args);
    cases.expect(name, got.exit == kExitError && got.lines.size() == 1 && got.lines[0].rfind(start, 0) == 0,
                 "expected exit 2 and one line that starts with: " + start + shown(got));
}

MG_REPO_CHECK(research_records, "research-records", "MG-3444 read-only checks of research's own records", run, selfTest);

}  // namespace mg::repo_check::research
