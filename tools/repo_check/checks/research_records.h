#pragma once
// Shared pieces of `mg_repo_check research-records` (MG-3444), the read-only checks of research's own records. The
// command has one part per kind of record; every part uses the same ledger path, research id form and planted-case
// helpers.
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "repo_check.h"

namespace mg::repo_check::research {

// The one place that names the research ledger; `--ledger <file>` replaces it for one run (MG-3444 FR-002).
inline constexpr const char* kLedgerPath = "docs/lab/paper/ledger.json";
// The folder of the claim records, their screening files and the review files; `--literature-dir <folder>` replaces it.
inline constexpr const char* kLiteratureDir = "docs/lab/paper/evidence/literature";
// Ends the message when that folder is missing: main doesn't have it.
inline constexpr const char* kLiteratureHome = "; the literature records are on branch research/paper";

// One part of the command: its options with a value, its options without one, and its functions.
struct Part {
    std::string name;
    std::vector<std::string> valueOptions;
    std::vector<std::string> flags;
    RunFn run = nullptr;
    SelfTestFn selfTest = nullptr;
};

// The path given with `option`, else `fallback`; a relative path starts at the repository root.
fs::path pathOption(const Context& ctx, std::string_view option, std::string_view fallback);

// A research id read at the start of a text: "RP-", its digits and any letters or digits directly after them.
// wellFormed: at least three digits and nothing directly after them.
struct IdText {
    std::string text;
    bool wellFormed = false;
};
IdText readId(std::string_view textFromRp);
bool isResearchId(std::string_view text);  // the whole text is one well-formed id

// The ids of the research ledger. False plus an error text when the ledger cannot be read.
bool readLedgerIds(const Context& ctx, std::set<std::string>* ids, std::string* error);

// Runs the whole command (option check included).
int run(const Context& ctx);

// ---- planted cases ----
// A small ledger that holds the given ids, at the default path of the planted tree.
void plantLedger(const TempTree& tree, const std::vector<std::string>& ids);
// Runs the command on a planted tree and compares the exit code and every output line.
void expectOutput(Cases& cases, const std::string& name, const TempTree& tree, const std::vector<std::string>& args,
                  int exit, const std::vector<std::string>& lines);
// Expects exit 2 and one line that starts with `start`. The rest of it names a file of the temporary tree.
void expectUnreadable(Cases& cases, const std::string& name, const TempTree& tree, const std::vector<std::string>& args,
                      const std::string& start);

// ---- parts ----
int runLedger(const Context& ctx);  // research_ledger.cpp
void selfTestLedger(Cases& cases, const Context& ctx);
int runRules(const Context& ctx);  // research_rules.cpp
void selfTestRules(Cases& cases, const Context& ctx);
int runRegisters(const Context& ctx);  // research_registers.cpp
void selfTestRegisters(Cases& cases, const Context& ctx);
int runProposals(const Context& ctx);  // research_proposals.cpp
void selfTestProposals(Cases& cases, const Context& ctx);

}  // namespace mg::repo_check::research
