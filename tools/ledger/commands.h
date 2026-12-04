// mg_ledger commands that write the ledger or judge a change to it (MG-838, R6-262): ports of cmd_record, cmd_set,
// cmd_wording, cmd_lint (with premerge_check.frozen_findings) and cmd_extend of scripts/ledger.py. Each returns the
// process exit code after printing what ledger.py prints; where ledger.py raises, PythonError is thrown (main prints
// the reason on stderr and exits 1; nothing is saved).
#pragma once

#include "ledger.h"

#include <optional>
#include <string>

namespace mgledger {

struct RecordArgs {
    std::string id, manifest;
    std::optional<std::string> tests;
    bool replace = false;
};
int cmdRecord(const Paths& paths, const RecordArgs& a);

struct SetArgs {
    std::string id, state;
    std::optional<std::string> blocker, next, divergence, note, reopenOwner;
};
int cmdSet(const Paths& paths, const SetArgs& a);

struct WordingArgs {
    std::string id, note;
};
int cmdWording(const Paths& paths, const WordingArgs& a);

struct LintArgs {
    std::optional<std::string> before;
    std::string base = "HEAD";
    long long from = 644;  // ROUND6_FIRST
    bool noFrozen = false;
};
int cmdLint(const Paths& paths, const LintArgs& a);

struct ExtendArgs {
    long long round = 0;
    bool dryRun = false;
    std::string baselineRev = "HEAD";
    std::optional<std::string> manifest;
    bool writeManifest = false, checkManifest = false;
};
int cmdExtend(const Paths& paths, const ExtendArgs& a);

}  // namespace mgledger
