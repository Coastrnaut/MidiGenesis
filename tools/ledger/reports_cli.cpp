// MG-839 (R6-263) commands. See reports_cli.h and contracts/cli.md of the feature spec.
//
//   mg_ledger [--root DIR] evidence [--check] [--stdout] [--out FILE]      feature_evidence.py
//   mg_ledger [--root DIR] owner-review [--write|--check] [--out FILE]     ledger.py owner-review
//   mg_ledger [--root DIR] baseline freeze|check|report|evidence-paths ... baseline_check.py
//   mg_ledger [--root DIR] ci-evidence record --run ID --commit SHA --from-json FILE [--out DIR]   ci_evidence.py
//
// --out FILE writes (or checks) FILE instead of the generated page, so tests never touch the real pages.
// MG_LEDGER_PATH selects the ledger for evidence and owner-review.
#include "reports_cli.h"

#include "baseline.h"
#include "ci_evidence.h"
#include "ledger.h"
#include "pyfmt.h"
#include "reports.h"
#include "text.h"

#include <cstdio>
#include <system_error>

namespace mgledger {

namespace fs = std::filesystem;

namespace {

const char* const kEvidenceRel = "docs/lab/engineering/reports/feature-evidence.md";
const char* const kOwnerReviewRel = "docs/lab/engineering/rounds/round2/owner-review.md";

int usage(const std::string& cmd, const std::string& why) {
    std::fprintf(stderr, "mg_ledger %s: %s\nusage: mg_ledger [--root DIR] evidence [--check] [--stdout] [--out FILE]\n"
                         "       mg_ledger [--root DIR] owner-review [--write|--check] [--out FILE]\n",
                 cmd.c_str(), why.c_str());
    return 2;
}

int internalError(const std::string& why) {
    std::fflush(stdout);
    std::fprintf(stderr, "mg_ledger: %s (the Python tool raises here)\n", why.c_str());
    return 1;
}

std::optional<Paths> paths(const std::optional<fs::path>& root) {
    return resolvePaths(root);
}

// The printed location of a page: relative to the root when it lies below it (Python's relative_to), else as given.
std::string shown(const fs::path& root, const fs::path& page, const char* rel, bool posix) {
    std::error_code ec;
    fs::path r = fs::relative(page, root, ec);
    std::string s = (!ec && !r.empty() && r.native().find(fs::path("..").native()) != 0) ? pathToUtf8(r.generic_string())
                                                                                        : pathToUtf8(page.generic_string());
    (void)rel;
    return posix ? s : nativeRel(s);
}

int cmdEvidence(const std::vector<std::string>& args, const std::optional<fs::path>& root) {
    bool check = false, toStdout = false;
    std::optional<std::string> out;
    for (size_t i = 0; i < args.size(); ++i) {
        if (args[i] == "--check") check = true;
        else if (args[i] == "--stdout") toStdout = true;
        else if (args[i] == "--out" && i + 1 < args.size()) out = args[++i];
        else return usage("evidence", "unrecognized arguments: " + args[i]);
    }
    auto p = paths(root);
    if (!p) return internalError("no repository root (no .git above the working directory); use --root");
    fs::path page = out ? pathFromUtf8(*out) : p->root / pathFromUtf8(kEvidenceRel);
    try {
        LoadedLedger l = loadLedger(p->ledger);
        std::string text = renderFeatureEvidence(l.doc, p->root);
        if (toStdout) {
            if (!pyWrite(text)) return internalError("UnicodeEncodeError: the page cannot be encoded for stdout");
            std::fflush(stdout);
            return 0;
        }
        if (check) {
            std::string current = readTextUtf8(page).value_or(std::string());
            if (current != text) {
                std::fprintf(stderr, "%s is out of date; run python scripts/feature_evidence.py\n",
                             shown(p->root, page, kEvidenceRel, false).c_str());
                return 1;
            }
            return 0;
        }
        std::error_code ec;
        fs::create_directories(page.parent_path(), ec);
        if (!writeFileBytes(page, text)) return internalError("cannot write " + pathToUtf8(page));
        pyWrite("wrote " + shown(p->root, page, kEvidenceRel, false) + " (" + std::to_string(pySplitlinesCount(text)) +
                " lines)\n");
        std::fflush(stdout);
        return 0;
    } catch (const PythonError& e) {
        return internalError(e.what());
    }
}

int cmdOwnerReview(const std::vector<std::string>& args, const std::optional<fs::path>& root) {
    bool write = false, check = false;
    std::optional<std::string> out;
    for (size_t i = 0; i < args.size(); ++i) {
        if (args[i] == "--write") write = true;
        else if (args[i] == "--check") check = true;
        else if (args[i] == "--out" && i + 1 < args.size()) out = args[++i];
        else return usage("owner-review", "unrecognized arguments: " + args[i]);
    }
    if (write && check) return usage("owner-review", "argument --check: not allowed with argument --write");
    auto p = paths(root);
    if (!p) return internalError("no repository root (no .git above the working directory); use --root");
    fs::path page = out ? pathFromUtf8(*out) : p->root / pathFromUtf8(kOwnerReviewRel);
    try {
        LoadedLedger l = loadLedger(p->ledger);
        std::string text = renderOwnerReview(l.doc);
        if (write) {
            if (!writeFileBytes(page, text)) return internalError("cannot write " + pathToUtf8(page));
            pyWrite("wrote " + shown(p->root, page, kOwnerReviewRel, true) + "\n");
            std::fflush(stdout);
            return 0;
        }
        if (check) {
            auto cur = readTextUtf8(page);
            if (!cur || *cur != text) {
                pyWrite("STALE " + shown(p->root, page, kOwnerReviewRel, true) +
                        " differs from the ledger; run owner-review --write\n");
                std::fflush(stdout);
                return 1;
            }
            pyWrite("owner review up to date\n");
            std::fflush(stdout);
            return 0;
        }
        if (!pyWrite(text)) return internalError("UnicodeEncodeError: the page cannot be encoded for stdout");
        pyWrite("\n");
        std::fflush(stdout);
        return 0;
    } catch (const PythonError& e) {
        return internalError(e.what());
    }
}

fs::path repoRoot(const std::optional<fs::path>& root, bool& ok) {
    auto p = paths(root);
    ok = p.has_value();
    return ok ? p->root : fs::path();
}

}  // namespace

bool dispatchReportCommand(const std::string& cmd, const std::vector<std::string>& args,
                           const std::optional<fs::path>& root, int& rc) {
    if (cmd == "evidence") {
        rc = cmdEvidence(args, root);
        return true;
    }
    if (cmd == "owner-review") {
        rc = cmdOwnerReview(args, root);
        return true;
    }
    if (cmd == "baseline" || cmd == "ci-evidence") {
        bool ok = false;
        fs::path repo = repoRoot(root, ok);
        if (!ok) {
            rc = internalError("no repository root (no .git above the working directory); use --root");
            return true;
        }
        try {
            rc = cmd == "baseline" ? cmdBaseline(repo, args) : cmdCiEvidence(repo, args);
        } catch (const PythonError& e) {
            rc = internalError(e.what());
        }
        return true;
    }
    return false;
}

}  // namespace mgledger
