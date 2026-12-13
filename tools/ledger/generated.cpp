// MG-840: `mg_ledger [--root DIR] generated-files list|check [--root DIR] [--all]`, port of
// scripts/generated_files.py (MG-652). Generated files are regenerated after a merge, never resolved by hand.
//
//   list   one line per generated file kind: kind<TAB>path<TAB>regeneration command
//   check  the UX inventory Markdown must equal the rendering of the committed inventory JSON (ux_render.cpp);
//          --root points it at a copy laid out like the repository; --all also runs the ledger-derived checks
//          (feature evidence, owner review) in process on the repository (global --root or the enclosing checkout).
//
// Same stdout lines and exit codes as the Python tool: 0 no drift, 1 drift, 2 usage error or missing/unreadable file
// (`generated_files: ERROR ...` on stderr). Intended text differences: `list` names `mg_ledger evidence`,
// `mg_ledger owner-review --write` and `mg_ledger premerge order ...` (the ported commands); argparse usage text on
// stderr names `mg_ledger generated-files`; prefix abbreviations are not accepted (plan A5). Offline; writes nothing.
#include "part4_cli.h"

#include "json.h"
#include "ledger.h"
#include "output.h"
#include "pyfmt.h"
#include "reports.h"
#include "text.h"
#include "ux_render.h"

#include <cstdio>
#include <system_error>

namespace mgledger {

namespace {

namespace fs = std::filesystem;

const char* const kUxRel = "tools/repo_check/data/ux";  // inventory.json
const char* const kUxMdRel = "tests/resources/generated/engineering/rounds/round3/ux";  // inventory.md, its rendering (MG-1112)
const char* const kEvidenceRel = "docs/lab/engineering/reports/feature-evidence.md";
const char* const kOwnerReviewRel = "docs/lab/engineering/rounds/round2/owner-review.md";
const char* const kUsage = "usage: mg_ledger generated-files [-h] [--root ROOT] [--all] {list,check}\n";

struct Kind {
    const char* kind;
    const char* path;
    const char* cmd;
};

const Kind kKinds[] = {
    {"ux-inventory-md", "tests/resources/generated/engineering/rounds/round3/ux/inventory.md",
     "cmake -DMODE=generate -DTOOL=<build>/tests/Release/mg_studio_tests.exe -DREPO_CHECK=<build>/Release/mg_repo_check.exe"
     " -DROOT=. -DWORK=<build>/ux -P tests/repo_check/r6-268/ux_inventory_driver.cmake"},
    {"ux-inventory-json", "tools/repo_check/data/ux/inventory.json",
     "cmake -DMODE=generate -DTOOL=<build>/tests/Release/mg_studio_tests.exe -DREPO_CHECK=<build>/Release/mg_repo_check.exe"
     " -DROOT=. -DWORK=<build>/ux -P tests/repo_check/r6-268/ux_inventory_driver.cmake"
     " (drift: ctest -R ux.inventory_drift)"},
    {"feature-evidence", "docs/lab/engineering/reports/feature-evidence.md", "mg_ledger evidence"},
    {"owner-review", "docs/lab/engineering/rounds/round2/owner-review.md", "mg_ledger owner-review --write"},
    {"golden-fixtures", "tests/fixtures/**",
     "re-pin with the owning suite's update step after the merge (merge golden-touching branches last:"
     " mg_ledger premerge order ...); never resolve by hand"},
};

int usageError(const std::string& why) {
    std::fflush(stdout);
    std::fprintf(stderr, "%smg_ledger generated-files: error: %s\n", kUsage, why.c_str());
    return 2;
}

int fileError(const std::string& why) {
    std::fflush(stdout);
    std::fprintf(stderr, "generated_files: ERROR %s\n", why.c_str());
    return 2;
}

void printHelp() {
    printLine(std::string(kUsage) +
              "\nMG-652 (R6-250, RP-167 P4): generated files are regenerated after a merge,\nnever resolved by hand.\n\n"
              "positional arguments:\n  {list,check}\n\noptions:\n  -h, --help    show this help message and exit\n"
              "  --root ROOT\n  --all");
    std::fflush(stdout);
}

// The path of one of the two inventory files as the tool shows it below the given root.
std::string shownPath(const std::string& rootText, const std::string& name) {
    std::string r = pyPathStr(rootText);
    std::string rel = std::string(name == "inventory.md" ? kUxMdRel : kUxRel) + "/" + name;
    return pyPathStr(r.empty() || r == "." ? rel : r + "/" + rel);
}

// render_ux(root): returns 0 after the comparison (the Markdown path appended to drift when it differs) or 2 after
// printing `generated_files: ERROR ...` (missing or unreadable file, where Python catches OSError/ValueError).
int renderUx(const fs::path& root, const std::string& rootText, std::vector<std::string>& drift) {
    const fs::path md = root / pathFromUtf8(kUxMdRel) / "inventory.md", js = root / pathFromUtf8(kUxRel) / "inventory.json";
    std::error_code ec1, ec2;
    const bool mdOk = fs::is_regular_file(md, ec1), jsOk = fs::is_regular_file(js, ec2);
    if (!mdOk || !jsOk) return fileError("missing " + shownPath(rootText, !mdOk ? "inventory.md" : "inventory.json"));
    Value inv;
    try {
        auto jsText = readTextUtf8(js);
        if (!jsText) return fileError("cannot read " + shownPath(rootText, "inventory.json"));
        inv = parse(*jsText);
    } catch (const ParseError& e) {
        return fileError(e.what());  // json.JSONDecodeError is a ValueError
    } catch (const PythonError& e) {
        if (std::string(e.what()).rfind("UnicodeDecodeError", 0) == 0) return fileError(e.what());  // ValueError
        throw;
    }
    const std::string want = renderUxInventoryMd(inv);  // KeyError/TypeError: Python raises (exit 1)
    std::optional<std::string> have;
    try {
        have = readTextUtf8(md);
    } catch (const PythonError& e) {
        return fileError(e.what());  // UnicodeDecodeError is a ValueError
    }
    if (!have) return fileError("cannot read " + shownPath(rootText, "inventory.md"));
    // have.replace("\r\n", "\n") == want.replace("\r\n", "\n"); have is already universal-newline text
    std::string w = want;
    for (size_t p = 0; (p = w.find("\r\n", p)) != std::string::npos;) w.erase(p, 1);
    if (*have != w) drift.push_back(std::string(kUxMdRel) + "/inventory.md");
    return 0;
}

// ledger_derived(): feature_evidence.py --check and ledger.py owner-review --check, in process (MG-839 renderers).
// Any failure of a check (stale page, unreadable ledger, exception) counts as drift, as a non-zero child exit did.
std::vector<std::string> ledgerDerived(const Paths& p) {
    std::vector<std::string> drift;
    bool evidenceOk = false;
    try {
        LoadedLedger l = loadLedger(p.ledger);
        std::string text = renderFeatureEvidence(l.doc, p.root);
        std::string current = readTextUtf8(p.root / pathFromUtf8(kEvidenceRel)).value_or(std::string());
        evidenceOk = current == text;
    } catch (const std::exception&) {
        evidenceOk = false;
    }
    if (!evidenceOk) drift.push_back(kEvidenceRel);
    bool ownerOk = false;
    try {
        LoadedLedger l = loadLedger(p.ledger);
        std::string text = renderOwnerReview(l.doc);
        const fs::path page = p.root / pathFromUtf8(kOwnerReviewRel);
        std::error_code ec;
        std::optional<std::string> cur;
        if (fs::is_regular_file(page, ec)) cur = readTextUtf8(page);
        ownerOk = cur && *cur == text;
    } catch (const std::exception&) {
        ownerOk = false;
    }
    if (!ownerOk) drift.push_back(kOwnerReviewRel);
    return drift;
}

}  // namespace

int runGeneratedFiles(const std::vector<std::string>& args, const std::optional<fs::path>& root) {
    std::optional<std::string> command, subRoot;
    bool all = false, onlyPos = false;
    std::vector<std::string> extra;
    for (size_t i = 0; i < args.size(); ++i) {
        const std::string& a = args[i];
        if (!onlyPos && a == "--") {
            onlyPos = true;
            continue;
        }
        if (!onlyPos && a.size() > 1 && a[0] == '-') {
            if (a == "-h" || a == "--help") {
                printHelp();
                return 0;
            }
            if (a == "--all") {
                all = true;
                continue;
            }
            if (a == "--root") {
                if (i + 1 >= args.size() || (args[i + 1].size() > 1 && args[i + 1][0] == '-'))
                    return usageError("argument --root: expected one argument");
                subRoot = args[++i];
                continue;
            }
            if (a.rfind("--root=", 0) == 0) {
                subRoot = a.substr(7);
                continue;
            }
            extra.push_back(a);
            continue;
        }
        if (!command) {
            if (a != "list" && a != "check")
                return usageError("argument command: invalid choice: '" + a + "' (choose from list, check)");
            command = a;
        } else {
            extra.push_back(a);
        }
    }
    if (!command) return usageError("the following arguments are required: command");
    if (!extra.empty()) {
        std::string s;
        for (size_t i = 0; i < extra.size(); ++i) s += (i ? " " : "") + extra[i];
        return usageError("unrecognized arguments: " + s);
    }
    if (*command == "list") {
        for (const Kind& k : kKinds) printLine(std::string(k.kind) + "\t" + k.path + "\t" + k.cmd);
        std::fflush(stdout);
        return 0;
    }
    std::optional<Paths> repo = resolvePaths(root);
    fs::path uxRoot;
    std::string rootText;
    if (subRoot) {
        uxRoot = pathFromUtf8(*subRoot);
        rootText = *subRoot;
    } else {
        if (!repo) return fileError("no repository root (no .git above the working directory); use --root");
        uxRoot = repo->root;
        rootText = pathToUtf8(repo->root);
    }
    std::vector<std::string> drift;
    if (int rc = renderUx(uxRoot, rootText, drift); rc != 0) return rc;
    if (all) {
        if (!repo) return fileError("no repository root (no .git above the working directory); use --root");
        for (auto& d : ledgerDerived(*repo)) drift.push_back(d);
    }
    for (const auto& p : drift)
        printLine("GENERATED-DRIFT " + p + " (differs from its regeneration; regenerate it, never resolve by hand)");
    printLine(std::string("generated_files check: ") + (drift.empty() ? "OK" : "FAIL"));
    std::fflush(stdout);
    return drift.empty() ? 0 : 1;
}

}  // namespace mgledger
