// no-python-tooling (CTest governance.r6_no_python_tooling / governance.r6_no_python_tooling_selftest; MG-869).
// Closes the tooling consolidation (owner, docs/lab/process/scripts-consolidation-plan.md): the repository's
// tooling is C++ and CMake. Every tracked Python or PowerShell file (.py .pyw .ps1 .psm1 .psd1, any letter case) must
// sit in an allowed place listed below with its reason; a temporary entry names the feature that removes its files.
//
//   mg_repo_check no-python-tooling [--root DIR] [--files FILE] [--self-test]
//
// Rules: not-allowed (a Python or PowerShell file outside every entry), stale (a permanent single-file entry whose
// file is gone), deleted-script-in-docs (a guarded doc names a script MG-869 deleted, as a whole word), readme
// (scripts/README.md missing, or not naming a Python or PowerShell file left directly in scripts/ or a scripts/
// subfolder that still holds one), deleted-returned (MG-2739: a listed file anywhere, allowed places included, whose
// file name is a deleted tooling script; see returnedNames()). Output: DEFECT lines, then ALLOWED / PENDING / RESOLVED lines, then
// "no python tooling: OK (<t> files, <a> allowed, <p> pending)" (exit 0) or "no python tooling: FAIL (<d> defects)"
// (exit 1); exit 2 when the file list or a guarded doc cannot be read. Read-only, offline, no process start.
//
// Divergences (spec Context): MG-869 was pulled forward by the owner on 2026-12-05 ahead of MG-866, and split by the
// lead into MG-869 (this), MG-869b and MG-869c; their files carry temporary entries until those features land.
// MG-869b became MG-870 (scripts/ledger.py, scripts/feature_evidence.py and their Python harnesses, deleted) and, after
// the lead's split of 2026-12-05, MG-873 (the four remaining ledger-family scripts, deleted; scripts/ now holds only
// README.md and the experiments folder).
#include <algorithm>
#include <functional>
#include <optional>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

enum class Kind { Permanent, Temporary };

struct Entry {
    std::string path;       // a folder ends with '/'; "specs/rp-" is the prefix of the research feature folders
    Kind kind = Kind::Permanent;
    std::string successor;  // temporary entries: MG-869c (port) (MG-866 entries removed when it landed)
    std::string reason;
};

bool startsWith(std::string_view s, std::string_view p) { return s.substr(0, p.size()) == p; }
bool endsWith(std::string_view s, std::string_view p) { return s.size() >= p.size() && s.substr(s.size() - p.size()) == p; }

bool isFolder(const Entry& e) { return endsWith(e.path, "/"); }
bool isPrefix(const Entry& e) { return e.path == "specs/rp-"; }

bool matches(const Entry& e, const std::string& rel) {
    if (isPrefix(e)) {  // specs/rp-<feature>/... : the research feature folder must be a whole component
        if (!startsWith(rel, e.path)) return false;
        const auto slash = rel.find('/', e.path.size());
        return slash != std::string::npos && slash > e.path.size();
    }
    if (isFolder(e)) return startsWith(rel, e.path);
    return rel == e.path;
}

const char* const kPending869c =
    "Python test harness: MG-869c ports it to C++/CMake (owner C++-first rule: port, not allowlist)";

// Lead decisions (MG-869, reversible). Permanent entries are the allowed places of the plan entry; temporary entries
// list what the follow-up features remove. A successor deletes its entries when it lands.
const std::vector<Entry>& realAllowlist() {
    static const std::vector<Entry> list = [] {
        std::vector<Entry> l = {
            // Owner request 2026-12-05 (MG-869): the DAW and Hyper-V owner tools moved from scripts/daw and
            // scripts/owner to the engineering-owned docs/lab/engineering/owner-tools/; named before docs/lab/ (first
            // match wins) so each keeps its own reason and a missing Hyper-V script is still a stale entry.
            // MG-1020 (F07-5): the Ableton control surface moved to tools/daw/ableton/ (host-required Python).
            {"tools/daw/ableton/", Kind::Permanent, "", "Ableton Live Remote Script (Live runs Python)"},
            {"docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1", Kind::Permanent, "",
             "owner-only Hyper-V clean-VM check (Hyper-V has no portable interface)"},
            {"docs/lab/", Kind::Permanent, "", "research and experiments (research-owned)"},
            {".specify/", Kind::Permanent, "", "vendored Spec Kit"},
            {".autonomy/evidence/", Kind::Permanent, "", "frozen evidence measurements"},
            {"scripts/experiments/", Kind::Permanent, "",
             "Round 6 experiment and paper-evidence pipeline (owner's experiments exception)"},
            {"tests/r6/runner/", Kind::Permanent, "", "tests of the Round 6 experiment runner in scripts/experiments/"},
            {"tests/r6/corpus/", Kind::Permanent, "", "tests of the Round 6 corpus loader in scripts/experiments/"},
            {"tests/r6/paper/", Kind::Permanent, "", "tests of the paper citation integrity check in scripts/experiments/"},
            {"tests/r6/stats/", Kind::Permanent, "", "tests of the power calculator in scripts/experiments/stats.py (MG-705)"},
            // MG-776/777/778/779/786 (2026-12-05): tests of the experiment pipeline in scripts/experiments/ (holdout
            // unseal in corpus.py, the E13/E14/E15 analyses and the evidence orchestrator; their shared planted root
            // is tests/r6/runner/entry_plant.py).
            // MG-974: the two holdout tests are C++ now; standin.py stays (the E43 and E63 tests import it).
            {"tests/r6/holdout/", Kind::Permanent, "", "synthetic holdout stand-in (standin.py) imported by the E43 and E63 tests"},
            // MG-769: planted-repository tests of evidence.py build-freeze and build-check.
            {"tests/r6/evidence_build/", Kind::Permanent, "",
             "tests of the evidence build freeze in scripts/experiments/evidence.py"},
            {"tests/r6/e01/", Kind::Permanent, "", "tests of the E01 analysis in scripts/experiments/"},
            {"tests/r6/e02/", Kind::Permanent, "", "tests of the E02 analysis in scripts/experiments/"},
            {"tests/r6/e07/", Kind::Permanent, "", "tests of the E07 analysis in scripts/experiments/"},
            {"tests/r6/e36/", Kind::Permanent, "", "tests of the E36 analysis in scripts/experiments/"},
            {"tests/r6/e41/", Kind::Permanent, "", "tests of the E41 analysis in scripts/experiments/"},
            {"tests/r6/e44/", Kind::Permanent, "", "tests of the E44 analysis in scripts/experiments/"},
            {"tests/r6/e46/", Kind::Permanent, "", "tests of the E46 analysis in scripts/experiments/"},
            {"tests/r6/e49/", Kind::Permanent, "", "tests of the E49 analysis in scripts/experiments/"},
            {"tests/r6/e50/", Kind::Permanent, "", "tests of the E50 analysis in scripts/experiments/"},
            {"tests/r6/e35/", Kind::Permanent, "", "tests of the E35 analysis in scripts/experiments/"},
            {"tests/r6/e42/", Kind::Permanent, "", "tests of the E42 analysis in scripts/experiments/"},
            {"tests/r6/e43/", Kind::Permanent, "", "tests of the E43 analysis in scripts/experiments/"},
            {"tests/r6/e32/", Kind::Permanent, "", "tests of the E32 analysis in scripts/experiments/ (MG-792)"},
            {"tests/r6/e56/", Kind::Permanent, "", "tests of the E56 analysis in scripts/experiments/"},
            {"tests/r6/e57/", Kind::Permanent, "", "tests of the E57 analysis in scripts/experiments/"},
            {"tests/r6/e58/", Kind::Permanent, "", "tests of the E58 analysis in scripts/experiments/"},
            {"tests/r6/e60/", Kind::Permanent, "", "tests of the E60 analysis in scripts/experiments/"},
            {"tests/r6/e63/", Kind::Permanent, "", "tests of the E63 analysis in scripts/experiments/"},
            {"tests/r6/e11/", Kind::Permanent, "", "tests of the E11 analysis in scripts/experiments/"},
            {"tests/r6/e13/", Kind::Permanent, "", "tests of the E13 analysis in scripts/experiments/"},
            {"tests/r6/e14/", Kind::Permanent, "", "tests of the E14 analysis in scripts/experiments/"},
            {"tests/r6/e15/", Kind::Permanent, "", "tests of the E15 analysis and the runner's endpoint poller"},
            {"tests/r6/e17/", Kind::Permanent, "", "tests of the E17 analysis in scripts/experiments/"},
            {"tests/r6/e26/", Kind::Permanent, "", "tests of the E26 analysis in scripts/experiments/"},
            {"tests/r6/e39/", Kind::Permanent, "", "tests of the E39 analysis in scripts/experiments/"},
            {"tests/r6/release/", Kind::Permanent, "", "tests of the MG-826 evidence release in scripts/experiments/evidence.py"},
            // MG-789/790/791: the journal, self-check and bundle tests sit beside the orchestrator's (resume/,
            // selfcheck/, bundle/), so the whole pipeline test folder is allowed.
            {"tests/r6/pipeline/", Kind::Permanent, "",
             "tests of the evidence pipeline in scripts/experiments/evidence.py (orchestrator, journal, self-check, bundle)"},
            // MG-908: the Python oracle the mg_evidence registry, selfcheck and transcript ports are compared with; it
            // imports evidence.py and studio.py and goes with them in the Python removal (MG-962..965).
            {"tests/evidence/registry/oracle.py", Kind::Temporary, "MG-962",
             "Python oracle of the mg_evidence registry/selfcheck/transcript ports (removed with that Python)"},
            // MG-910..912: the Python oracles of the mg_evidence evidence-pack ports (bundle, lineage, claims, tables,
            // results, cards, bundle, claims); they import evidence.py and go with it in the Python removal (MG-962).
            {"tests/evidence/results/oracle.py", Kind::Temporary, "MG-962",
             "Python oracle of the mg_evidence results port (removed with evidence.py)"},
            {"tests/evidence/cards/oracle.py", Kind::Temporary, "MG-962",
             "Python oracle of the mg_evidence cards port (removed with evidence.py)"},
            {"tests/evidence/bundle/oracle.py", Kind::Temporary, "MG-962",
             "Python oracle of the mg_evidence bundle and lineage port (removed with evidence.py)"},
            {"tests/evidence/claims/oracle.py", Kind::Temporary, "MG-962",
             "Python oracle of the mg_evidence claims and tables port (removed with evidence.py)"},
            // MG-940/941: the Track C equivalence harness of E51, E48, E49, E42 and E47; it drives the old analysis.py
            // (the MG_R7_ORACLE export) and run_experiment.py and goes with that Python in its removal (MG-965).
            {"tests/evidence/entries/m4/equiv_m4.py", Kind::Temporary, "MG-965",
             "Track C equivalence harness of the wave-4 entries (removed with the experiment Python)"},
            // MG-909: tests of the shared helpers and the recording step in scripts/experiments/run_experiment.py.
            {"tests/r6/r7/", Kind::Permanent, "", "tests of the Round 7 runner helpers in scripts/experiments/"},
            {"tests/r6/e47/", Kind::Permanent, "", "tests of the E47 analysis in scripts/experiments/"},
            {"tests/r6/e48/", Kind::Permanent, "", "tests of the E48 analysis in scripts/experiments/"},
            {"tests/r6/e51/", Kind::Permanent, "", "tests of the E51 analysis in scripts/experiments/"},
            {"tests/r6/e64/", Kind::Permanent, "", "tests of the E64 analysis in scripts/experiments/"},
            {"tests/r6/e65/", Kind::Permanent, "", "tests of the E65 analysis in scripts/experiments/"},
            {"tests/r6/e03/", Kind::Permanent, "", "tests of the E03 analysis in scripts/experiments/"},
            {"tests/r6/e59/", Kind::Permanent, "", "tests of the E59 analysis in scripts/experiments/"},
            // MG-770/771/773/780 (2026-12-06): tests of the E04, E05, E08 and E09 analyses.
            {"tests/r6/e04/", Kind::Permanent, "", "tests of the E04 analysis in scripts/experiments/"},
            {"tests/r6/e05/", Kind::Permanent, "", "tests of the E05 analysis in scripts/experiments/"},
            {"tests/r6/e08/", Kind::Permanent, "", "tests of the E08 analysis in scripts/experiments/"},
            {"tests/r6/e09/", Kind::Permanent, "", "tests of the E09 analysis in scripts/experiments/"},
            // MG-775 (2026-12-06): tests of the E06 analysis.
            {"tests/r6/e06/", Kind::Permanent, "", "tests of the E06 analysis in scripts/experiments/"},
            // MG-781 (2026-12-06): tests of the E10 analysis.
            {"tests/r6/e10/", Kind::Permanent, "", "tests of the E10 analysis in scripts/experiments/"},
            {"tests/r6/e52/", Kind::Permanent, "", "tests of the E52 analysis in scripts/experiments/"},
            {"tests/r6/e34/", Kind::Permanent, "", "tests of the E34 analysis in scripts/experiments/"},
            {"tests/r6/e29/", Kind::Permanent, "", "tests of the E29 analysis in scripts/experiments/"},
            {"tests/r6/e31/", Kind::Permanent, "", "tests of the E31 analysis in scripts/experiments/"},
            {"specs/rp-", Kind::Permanent, "",
             "research-owned Spec Kit features (specs/rp-*/), never run by the build or CTest"},
        };
        for (const char* f : {"tests/scripts/test_workspace_fault_oracle.py",
                              "tests/scripts/test_workspace_sqlite_oracle.py"})  // MG-1083d: tests/r6/process/planted.py retired
            l.push_back({f, Kind::Temporary, "MG-869c (port)", kPending869c});
        return l;
    }();
    return list;
}

// Scripts deleted from scripts/ by MG-869 (successor in parentheses): run-gates.ps1, preflight.ps1, check-repro.ps1
// (cmake --workflow --preset gate, cmake -P cmake/gate.cmake), agent_slot.ps1 (cmake -P cmake/agent_slot.cmake),
// workspace_adr_check.py (mg_repo_check workspace-adr), source_register.py (helpers/source_register.h),
// register_layout_measure.py (none, no caller), repo_files.py (helpers/files.cpp; its private copy went with
// MG-866, which ported the holdout seal check). Deleted by MG-870: ledger.py and feature_evidence.py (mg_ledger). Deleted by MG-873:
// round6_bootstrap.py (mg_ledger round), speckit_feature.py (mg_ledger bind), premerge_check.py (mg_ledger premerge),
// baseline_check.py (mg_ledger baseline).
const std::vector<std::string>& deletedScripts() {
    static const std::vector<std::string> d = {"run-gates.ps1",          "preflight.ps1",     "check-repro.ps1",
                                               "agent_slot.ps1",         "workspace_adr_check.py", "source_register.py",
                                               "register_layout_measure.py", "repo_files.py", "ledger.py",
                                               "feature_evidence.py",    "round6_bootstrap.py", "speckit_feature.py",
                                               "premerge_check.py",      "baseline_check.py"};
    return d;
}

// MG-2739 (extends MG-869; R8-466 AC-4, research R-IDEA-6015): tooling scripts that were deleted stay deleted
// everywhere. The allowed places are whole folders (docs/lab/, tests/r6/runner/, ...), so without this rule a deleted
// script restored there would pass. A listed file whose last path part equals one of these names (any letter case)
// is a [deleted-returned] defect. The consolidation plan once said to move register_layout_measure.py and
// source_register_replay.py to docs/lab/eng-support/tools/; both were deleted instead (no caller; successor none).
// Kept apart from deletedScripts() so the docs rule above is unchanged.
struct Returned {
    const char* name;
    const char* deletedBy;
    const char* successor;
};
const std::vector<Returned>& returnedNames() {
    static const std::vector<Returned> r = {
        {"run-gates.ps1", "MG-869", "cmake --workflow --preset gate / cmake/gate.cmake"},
        {"preflight.ps1", "MG-869", "cmake/gate.cmake"},
        {"check-repro.ps1", "MG-869", "cmake/gate.cmake"},
        {"agent_slot.ps1", "MG-869", "cmake/agent_slot.cmake"},
        {"workspace_adr_check.py", "MG-869", "mg_repo_check workspace-adr"},
        {"source_register.py", "MG-869", "tools/repo_check helpers/source_register.h"},
        {"register_layout_measure.py", "MG-869", "none (one-off measurement, no caller)"},
        {"repo_files.py", "MG-869", "tools/repo_check helpers/files.cpp"},
        {"ledger.py", "MG-870", "mg_ledger"},
        {"feature_evidence.py", "MG-870", "mg_ledger evidence"},
        {"round6_bootstrap.py", "MG-873", "mg_ledger round"},
        {"speckit_feature.py", "MG-873", "mg_ledger bind"},
        {"premerge_check.py", "MG-873", "mg_ledger premerge"},
        {"baseline_check.py", "MG-873", "mg_ledger baseline"},
        {"source_register_replay.py", "MG-854", "none (one-off measurement, no caller)"},
    };
    return r;
}

bool isPyOrPs(const std::string& rel) {
    const std::string l = asciiLower(rel);
    for (const char* e : {".py", ".pyw", ".ps1", ".psm1", ".psd1"})
        if (endsWith(l, e)) return true;
    return false;
}

bool guardedDoc(const std::string& rel) {
    if (rel == "CLAUDE.md" || rel == "CONTRIBUTING.md" || rel == "README.md") return true;
    // RP-186 (owner 2026-12-05): docs/process/speckit.md moved to docs/lab/process/speckit.md (the folder is gone);
    // docs/cli/ and docs/mcp/ hold public pages now.
    if (rel == "docs/lab/process/speckit.md") return true;
    if (!endsWith(asciiLower(rel), ".md")) return false;
    return startsWith(rel, "docs/guides/") || startsWith(rel, "docs/cli/") || startsWith(rel, "docs/mcp/") ||
           startsWith(rel, "docs/architecture/");
}

bool wordChar(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}

// The deleted script names a line mentions as whole words (not preceded by a word character, '-' or '.', not
// followed by a word character).
std::vector<std::string> deletedNamesIn(const std::string& line) {
    std::vector<std::string> out;
    for (const auto& name : deletedScripts()) {
        std::size_t pos = 0;
        while ((pos = line.find(name, pos)) != std::string::npos) {
            const bool before = pos == 0 || !(wordChar(line[pos - 1]) || line[pos - 1] == '-' || line[pos - 1] == '.');
            const std::size_t end = pos + name.size();
            const bool after = end >= line.size() || !wordChar(line[end]);
            if (before && after) {
                out.push_back(name);
                break;
            }
            pos = end;
        }
    }
    return out;
}

using Reader = std::function<std::optional<std::string>(const std::string&)>;

struct Result {
    int exit = kExitOk;
    std::vector<std::string> lines;
};

Result scan(const std::vector<std::string>& files, const Reader& read, const std::vector<Entry>& allow) {
    Result r;
    std::vector<std::string> defects, info;
    std::map<std::size_t, std::size_t> count;  // entry index -> files
    std::size_t total = 0, allowed = 0, pending = 0;
    const std::set<std::string> fileSet(files.begin(), files.end());
    for (const auto& f : files) {
        if (!isPyOrPs(f)) continue;
        ++total;
        std::size_t hit = allow.size();
        for (std::size_t i = 0; i < allow.size() && hit == allow.size(); ++i)
            if (allow[i].kind == Kind::Permanent && matches(allow[i], f)) hit = i;
        for (std::size_t i = 0; i < allow.size() && hit == allow.size(); ++i)
            if (allow[i].kind == Kind::Temporary && matches(allow[i], f)) hit = i;
        if (hit == allow.size()) {
            defects.push_back("DEFECT " + f + ":1 [not-allowed] Python or PowerShell file outside the allowed places "
                                               "(port it to mg_repo_check, mg_ledger or a cmake -P script)");
            continue;
        }
        ++count[hit];
        if (allow[hit].kind == Kind::Permanent) ++allowed;
        else ++pending;
    }
    // MG-2739: deleted tooling scripts stay deleted everywhere (allowed places included).
    for (const auto& f : files) {
        const auto slash = f.find_last_of('/');
        const std::string base = asciiLower(slash == std::string::npos ? f : f.substr(slash + 1));
        for (const auto& d : returnedNames())
            if (base == d.name)
                defects.push_back("DEFECT " + f + ":1 [deleted-returned] " + d.name + " was deleted by " + d.deletedBy +
                                  " (successor: " + d.successor + ")");
    }
    for (std::size_t i = 0; i < allow.size(); ++i) {
        const Entry& e = allow[i];
        const std::size_t n = count.count(i) ? count[i] : 0;
        if (e.kind == Kind::Permanent) {
            if (!isFolder(e) && !isPrefix(e) && !fileSet.count(e.path))
                defects.push_back("DEFECT " + e.path + ":1 [stale] stale allowlist entry (" + e.reason + ")");
            else if (n) info.push_back("ALLOWED " + e.path + " (" + std::to_string(n) + " files): " + e.reason);
        } else if (n) {
            info.push_back("PENDING " + e.successor + " " + e.path + " (" + std::to_string(n) + " files): " + e.reason);
        } else {
            info.push_back("RESOLVED " + e.path + " (" + e.successor + "): remove this temporary entry");
        }
    }
    // Docs rule.
    for (const auto& f : files) {
        if (!guardedDoc(f)) continue;
        const auto text = read(f);
        if (!text) {
            r.lines.push_back("ERROR cannot read guarded doc " + f);
            r.exit = kExitError;
            return r;
        }
        int n = 0;
        for (const auto& line : splitLines(*text)) {
            ++n;
            for (const auto& name : deletedNamesIn(line))
                defects.push_back("DEFECT " + f + ":" + std::to_string(n) + " [deleted-script-in-docs] names deleted script " +
                                  name);
        }
    }
    // README rule.
    if (!fileSet.count("scripts/README.md")) {
        defects.push_back("DEFECT scripts/README.md:1 [readme] scripts/README.md missing");
    } else {
        const auto text = read("scripts/README.md");
        if (!text) {
            r.lines.push_back("ERROR cannot read scripts/README.md");
            r.exit = kExitError;
            return r;
        }
        std::set<std::string> need;
        for (const auto& f : files) {
            if (!isPyOrPs(f) || !startsWith(f, "scripts/")) continue;
            const auto slash = f.find('/', 8);
            need.insert(slash == std::string::npos ? f : f.substr(0, slash + 1));
        }
        for (const auto& n : need)
            if (text->find(n) == std::string::npos)
                defects.push_back("DEFECT scripts/README.md:1 [readme] does not name " + n);
    }
    r.lines = defects;
    r.lines.insert(r.lines.end(), info.begin(), info.end());
    if (defects.empty()) {
        r.lines.push_back("no python tooling: OK (" + std::to_string(total) + " files, " + std::to_string(allowed) +
                          " allowed, " + std::to_string(pending) + " pending)");
    } else {
        r.lines.push_back("no python tooling: FAIL (" + std::to_string(defects.size()) + " defects)");
        r.exit = kExitDefects;
    }
    return r;
}

int run(const Context& ctx) {
    if (ctx.files && !readText(*ctx.files)) {
        std::cout << "ERROR cannot read the file list " << utf8(*ctx.files) << "\n";
        return kExitError;
    }
    const auto files = listFiles(ctx.root, ctx.files);
    const Reader read = [&](const std::string& rel) { return readText(ctx.root / pathFromUtf8(rel)); };
    const Result r = scan(files, read, realAllowlist());
    for (const auto& l : r.lines) std::cout << l << "\n";
    return r.exit;
}

// ---------------------------------------------------------------------------------------------------------------
// self-test (planted trees; nothing planted is ever committed)

const char* const kReadme = "scripts/experiments/\n";

Outcome runTree(const std::vector<std::pair<std::string, std::string>>& planted, bool withReadme = true) {
    TempTree t("no_python_tooling");
    if (withReadme) t.write("scripts/README.md", kReadme);
    t.write("docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1", "# owner\n");
    for (const auto& [rel, text] : planted) t.write(rel, text);
    Context k;
    k.root = t.root();
    return runCaptured(&run, k);
}

void selfTest(Cases& c, const Context&) {
    // User story 1: not allowed.
    const std::pair<const char*, const char*> bad[] = {
        {"scripts/new_check.py", "planted-scripts-py"},  {"tests/foo/bar.ps1", "planted-tests-ps1"},
        {"tools/x/Run.PS1", "planted-upper-case"},       {"tests/x/helper.psm1", "planted-psm1"},
        {"scripts/premerge_check2.py", "planted-next-to-file-entry"}, {"docs/labx/a.py", "planted-look-alike-folder"},
        {"scripts/r6x.py", "planted-look-alike-r6"},     {"specs/rp-x.py", "planted-rp-prefix-not-folder"},
        {"scripts/daw/ableton/x/__init__.py", "planted-former-daw-folder"}, {"scripts/owner/x.ps1", "planted-former-owner-folder"},
        {"scripts/r6/x.py", "planted-former-r6-folder"},
        {"scripts/ledger.py", "planted-deleted-ledger-py"}, {"scripts/feature_evidence.py", "planted-deleted-feature-evidence"},
        {"tests/scripts/test_ledger.py", "planted-deleted-harness"},
        {"scripts/premerge_check.py", "planted-deleted-premerge"}, {"scripts/round6_bootstrap.py", "planted-deleted-round"},
        {"scripts/speckit_feature.py", "planted-deleted-bind"},    {"scripts/baseline_check.py", "planted-deleted-baseline"},
        // MG-866 ported the old Python test folders; a Python file there is no longer allowed.
        {"tests/r6/hardening/x.py", "planted-ported-866-folder"}, {"tests/cli/studio/core/studio_cli_check.py", "planted-ported-866-file"},
        // MG-974 converted the taxonomy tests (and deleted fixture.py); no Python is left there.
        {"tests/r6/mgl/taxonomy/x.py", "planted-ported-974-folder"},
    };
    for (const auto& [rel, name] : bad) {
        const auto o = runTree({{rel, "x = 1\n"}});
        c.expect(name, o.exit == kExitDefects && o.contains(std::string("DEFECT ") + rel + ":1 [not-allowed]") &&
                           o.contains("no python tooling: FAIL"),
                 std::string("a planted ") + rel + " must fail the guard");
    }
    // User story 2: allowed places pass.
    {
        const auto o = runTree({{"docs/lab/x/tool.py", ""},
                                {"scripts/experiments/x.py", ""},
                                {".specify/scripts/python/x.py", ""},
                                {"tools/daw/ableton/x/__init__.py", ""},
                                {"tests/r6/runner/x.py", ""},
                                {"tests/r6/corpus/x.py", ""},
                                {"tests/r6/paper/x/y.py", ""},
                                {"tests/r6/stats/x.py", ""},
                                {"tests/r6/e14/x.py", ""},
                                {".autonomy/evidence/MG-1/x.py", ""},
                                {"specs/rp-001-x/contracts/y.py", ""},
                                {"tests/scripts/test_workspace_fault_oracle.py", ""},
                                {"tools/x/a.pyc", ""},
                                {"tests/x/notes.md", "python x.py\n"}});
        c.expect("allowed-places-pass", o.exit == kExitOk &&
                                            o.contains("no python tooling: OK (13 files, 12 allowed, 1 pending)"),
                 "permanent places pass; temporary entries pass as pending; .pyc and .md are ignored");
        c.expect("allowed-line", o.contains("ALLOWED docs/lab/ (1 files): research and experiments"), "ALLOWED line with reason");
        c.expect("no-866", !o.contains("MG-866"), "MG-866 left no temporary entry (its folders are ported)");
        c.expect("no-873", !o.contains("MG-873"), "MG-873 left no temporary entry (its four scripts are deleted)");
        c.expect("pending-869c", o.contains("PENDING MG-869c (port) tests/scripts/test_workspace_fault_oracle.py (1 files)"),
                 "PENDING MG-869c (port) line");
        c.expect("resolved", o.contains("RESOLVED tests/scripts/test_workspace_sqlite_oracle.py (MG-869c (port))"),
                 "an empty temporary entry is RESOLVED");
    }
    // Stale permanent file entry.
    {
        TempTree t("no_python_tooling");
        t.write("scripts/README.md", kReadme);
        Context k;
        k.root = t.root();
        const auto o = runCaptured(&run, k);
        c.expect("stale-hyperv", o.exit == kExitDefects && o.contains("DEFECT docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1:1 [stale]"),
                 "a missing permanent file entry is stale");
    }
    // User story 3: docs and README.
    {
        const auto o = runTree({{"docs/guides/x.md", "intro\nrun `scripts/run-gates.ps1 -Feature MG-1`\n"},
                                {"CLAUDE.md", "prepare with agent_slot.ps1 -Slot 2\n"},
                                {"docs/lab/process/speckit.md", "run scripts/run-gates.ps1\n"}});
        c.expect("docs-hit-guide", o.exit == kExitDefects &&
                                       o.contains("DEFECT docs/guides/x.md:2 [deleted-script-in-docs] names deleted script run-gates.ps1"),
                 "a guide naming a deleted script fails");
        c.expect("docs-hit-claude", o.contains("DEFECT CLAUDE.md:1 [deleted-script-in-docs] names deleted script agent_slot.ps1"),
                 "CLAUDE.md naming a deleted script fails");
        c.expect("docs-hit-speckit",
                 o.contains("DEFECT docs/lab/process/speckit.md:1 [deleted-script-in-docs] names deleted script run-gates.ps1"),
                 "the Spec Kit process page (moved to docs/lab/process by RP-186) naming a deleted script fails");
    }
    {
        const auto o = runTree({{"docs/guides/z.md", "validate with python -I scripts/ledger.py validate\n"},
                                {"CONTRIBUTING.md", "regenerate with feature_evidence.py\n"}});
        c.expect("docs-hit-ledger-py", o.exit == kExitDefects &&
                                           o.contains("DEFECT docs/guides/z.md:1 [deleted-script-in-docs] names deleted script ledger.py"),
                 "a guide naming ledger.py fails (MG-870)");
        c.expect("docs-hit-feature-evidence",
                 o.contains("DEFECT CONTRIBUTING.md:1 [deleted-script-in-docs] names deleted script feature_evidence.py"),
                 "a guarded doc naming feature_evidence.py fails (MG-870)");
    }
    {
        const auto o = runTree({{"docs/guides/b.md", "bind with python -I scripts/speckit_feature.py MG-1\n"},
                                {"README.md", "premerge_check.py; baseline_check.py\n"},
                                {"docs/lab/process/speckit.md", "round6_bootstrap.py amend-apply\n"}});
        c.expect("docs-hit-part-b", o.exit == kExitDefects &&
                     o.contains("DEFECT docs/guides/b.md:1 [deleted-script-in-docs] names deleted script speckit_feature.py") &&
                     o.contains("DEFECT README.md:1 [deleted-script-in-docs] names deleted script premerge_check.py") &&
                     o.contains("DEFECT README.md:1 [deleted-script-in-docs] names deleted script baseline_check.py") &&
                     o.contains("DEFECT docs/lab/process/speckit.md:1 [deleted-script-in-docs] names deleted script round6_bootstrap.py"),
                 "a guarded doc naming one of the four part B scripts fails (MG-873)");
        const auto p = runTree({{"docs/guides/b.md", "mg_ledger premerge check prints `premerge_check check: OK`\n"}});
        c.expect("docs-non-hits-part-b", p.exit == kExitOk, "the premerge_check message prefix is not a hit");
    }
    {
        const auto o = runTree({{"docs/guides/z.md", "mg_ledger validate; test_ledger.py history; mg_ledger.pyx\n"}});
        c.expect("docs-non-hits-ledger", o.exit == kExitOk, "mg_ledger and longer names are not hits for ledger.py");
    }
    {
        const auto o = runTree({{"docs/guides/x.md", "cmake -P cmake/agent_slot.cmake; mg_repo_check workspace-adr; my-repo_files.pyx\n"},
                                {"docs/lab/x.md", "scripts/run-gates.ps1\n"},
                                {"docs/lab/process/speckit.md","my_run-gates.ps1 and myrepo_files.py\n"}});
        c.expect("docs-non-hits", o.exit == kExitOk, "successor names, docs/lab pages and longer words are not hits");
    }
    {
        const auto o = runTree({}, false);
        c.expect("readme-missing", o.exit == kExitDefects && o.contains("DEFECT scripts/README.md:1 [readme] scripts/README.md missing"),
                 "a missing scripts/README.md fails");
    }
    {
        const auto o = runTree({{"scripts/README.md", "nothing here\n"}, {"scripts/experiments/x.py", ""}}, false);
        c.expect("readme-omits", o.exit == kExitDefects && o.contains("DEFECT scripts/README.md:1 [readme] does not name scripts/experiments/"),
                 "a README that omits a remaining file fails");
    }
    // MG-2739: a deleted tooling script restored anywhere fails, allowed places included; look-alike names pass.
    {
        const std::pair<const char*, const char*> back[] = {
            {"docs/lab/eng-support/tools/register_layout_measure.py", "deleted-returned-eng-support"},
            {"docs/lab/x/source_register_replay.py", "deleted-returned-docs-lab"},
            {"tests/r6/runner/ledger.py", "deleted-returned-allowed-tests"},
            {"docs/lab/x/LEDGER.PY", "deleted-returned-letter-case"},
        };
        for (const auto& [rel, name] : back) {
            const auto o = runTree({{rel, "x = 1\n"}});
            c.expect(name, o.exit == kExitDefects && o.contains(std::string("DEFECT ") + rel + ":1 [deleted-returned]") &&
                               !o.contains(std::string("DEFECT ") + rel + ":1 [not-allowed]"),
                     std::string("a restored ") + rel + " must fail as deleted-returned (it is in an allowed place)");
        }
        const auto o = runTree({{"docs/lab/x/my_ledger.py", ""}, {"docs/lab/x/ledger.pyx", ""}, {"docs/lab/x/ledger.py.md", ""}});
        c.expect("deleted-returned-look-alike", o.exit == kExitOk && !o.contains("[deleted-returned]"),
                 "names that only contain a deleted name are not hits");
        // All fifteen names, written out here a second time, with the whole line a person reads.
        const std::pair<const char*, const char*> names[] = {
            {"run-gates.ps1", "MG-869 (successor: cmake --workflow --preset gate / cmake/gate.cmake)"},
            {"preflight.ps1", "MG-869 (successor: cmake/gate.cmake)"},
            {"check-repro.ps1", "MG-869 (successor: cmake/gate.cmake)"},
            {"agent_slot.ps1", "MG-869 (successor: cmake/agent_slot.cmake)"},
            {"workspace_adr_check.py", "MG-869 (successor: mg_repo_check workspace-adr)"},
            {"source_register.py", "MG-869 (successor: tools/repo_check helpers/source_register.h)"},
            {"register_layout_measure.py", "MG-869 (successor: none (one-off measurement, no caller))"},
            {"repo_files.py", "MG-869 (successor: tools/repo_check helpers/files.cpp)"},
            {"ledger.py", "MG-870 (successor: mg_ledger)"},
            {"feature_evidence.py", "MG-870 (successor: mg_ledger evidence)"},
            {"round6_bootstrap.py", "MG-873 (successor: mg_ledger round)"},
            {"speckit_feature.py", "MG-873 (successor: mg_ledger bind)"},
            {"premerge_check.py", "MG-873 (successor: mg_ledger premerge)"},
            {"baseline_check.py", "MG-873 (successor: mg_ledger baseline)"},
            {"source_register_replay.py", "MG-854 (successor: none (one-off measurement, no caller))"},
        };
        std::string missing;
        for (const auto& [name, rest] : names) {
            const std::string rel = std::string("docs/lab/x/") + name;
            const auto all = runTree({{rel, "x = 1\n"}});
            if (all.exit != kExitDefects || !all.contains("DEFECT " + rel + ":1 [deleted-returned] " + name + " was deleted by " + rest))
                missing += std::string(" ") + name;
        }
        c.expect("deleted-returned-every-name", missing.empty() && returnedNames().size() == std::size(names),
                 "each of the 15 deleted names is reported with its feature and successor; wrong:" + missing);
    }
    // Input error: unreadable file list.
    {
        TempTree t("no_python_tooling");
        Context k;
        k.root = t.root();
        k.files = t.root() / "missing-list.txt";
        const auto o = runCaptured(&run, k);
        c.expect("unreadable-list", o.exit == kExitError && o.contains("ERROR cannot read the file list"),
                 "an unreadable file list exits 2");
    }
    // The real allowlist is well formed: unique paths, reasons, temporary entries with a known successor.
    {
        std::set<std::string> seen;
        bool ok = true;
        for (const auto& e : realAllowlist()) {
            ok = ok && seen.insert(e.path).second && !e.reason.empty();
            if (e.kind == Kind::Temporary)
                ok = ok && (e.successor == "MG-869c (port)" || e.successor == "MG-962" || e.successor == "MG-965");
        }
        c.expect("allowlist-well-formed", ok, "unique paths, reasons, known successors (MG-869c, MG-962, MG-965)");
    }
}

}  // namespace

MG_REPO_CHECK(no_python_tooling, "no-python-tooling",
              "no Python or PowerShell tooling outside the allowed places; docs name no deleted script (MG-869)", run,
              selfTest);

}  // namespace mg::repo_check
