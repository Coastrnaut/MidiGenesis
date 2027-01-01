// mg_ledger: portable C++20 ledger tool (MG-837: `validate` and `roundtrip`; MG-838: `record`, `set`,
// `wording`, `lint` and `extend`; MG-839/MG-840: reports, bind, premerge, round; MG-870: `current`, `real`, `summary`).
// It replaced scripts/ledger.py, which MG-870 deleted; the behaviour it was proven equal to byte for byte is kept by
// the fixed expected-output tests in tests/ledger_cpp (governance.r6_ledger_cpp_*).
//
//   mg_ledger [--root DIR] validate          check the ledger invariants (exit 1 on any violation)
//   mg_ledger [--root DIR] roundtrip IN OUT  load IN and write it unchanged to OUT in the ledger writer form
//   mg_ledger [--root DIR] record ID MANIFEST [--tests REGEX] [--replace]
//   mg_ledger [--root DIR] set ID STATE [--blocker T] [--next T] [--divergence T] [--note T] [--reopen-owner R]
//   mg_ledger [--root DIR] wording ID --note TEXT
//   mg_ledger [--root DIR] repath --from OLD --to NEW --note TEXT   record an allowed path substitution (chore C39):
//                                 the frozen-spec checks accept a changed gated spec file that equals its gated blob
//                                 once every recorded NEW is replaced by its OLD; experiment registration is refused
//   mg_ledger [--root DIR] registration-unchanged --base REV [--head REV]   frozen.json, every file it pins and the
//                                 deviation logs are byte-identical between REV and HEAD (run after a folder move)
//   mg_ledger [--root DIR] registration-paths   print the registration paths at HEAD, one per line (MG-1184; read
//                                 only; exit 2 when the list is empty)
//   mg_ledger [--root DIR] lint [--before FILE | --base REV] [--from N] [--no-frozen]
//   mg_ledger [--root DIR] extend --round N [--dry-run] [--baseline-rev REV] [--manifest P]
//                                 [--write-manifest | --check-manifest]
//   mg_ledger [--root DIR] current ID        set the active feature
//   mg_ledger [--root DIR] real ID STATE [--note T] [--evidence FILE] [--kind K]   real-validation sub-gate state
//   mg_ledger [--root DIR] summary           state counts and planned, not appended ids
//   mg_ledger [--root DIR] backlog [--state S]   the open features with predecessors and labels (CR-19, backlog.h)
//                                 --recordable: ids recordable under the open start labels (MG-1143, backlog.h)
//   mg_ledger [--root DIR] allocate [--count N] | --apply --name T --slug S --deps L --scope T --acceptance T --note T
//                                 the next free MG id; dry run by default (CR-19, backlog.h)
//   mg_ledger [--root DIR] allocate --from-tsv FILE [--apply] | amend-acceptance --from-tsv FILE [--apply]
//                                 | note --from-tsv FILE [--apply]
//                                 many entries or acceptance amendments, one load and one write (backlog.h)
//   mg_ledger [--root DIR] respec --from-tsv FILE [--apply]   correct the spec_path of features not passed (backlog.h)
//   mg_ledger [--root DIR] spec-history map|show|verify|audit ...   reachable spec history (MG-1003, spec_history.h)
//   mg_ledger [--root DIR] spec-lifecycle status|plan|dry-run|apply ...   feature lifecycle, staged spec deletion
//                                                                   (MG-1086, spec_lifecycle.h; apply needs an owner
//                                                                   authorization record, refused otherwise)
//   mg_ledger [--root DIR] reference add|relabel|list ...   outside references, saved only with the origin of their
//                                                          licence label (MG-2151, references.h)
//
// Exit codes: 0 ok / valid, 1 violations or an internal error (nothing on stdout, reason on stderr), 2 usage error
// (and the exit codes 2 of lint and extend). Environment: MG_LEDGER_PATH, MG_PLAN_PATH, MG_ID_MAP_PATH;
// MG_LEDGER_NOW fixes the written time and MG_LEDGER_FROZEN_REV the commit lint's frozen-spec part reads instead of
// HEAD (tests only).
// Option parsing follows argparse for the documented spellings (`--opt VALUE`, `--opt=VALUE`, options between
// positionals); argparse's prefix abbreviations are not reproduced (plan A3).
#include "archive.h"
#include "backlog.h"
#include "commands.h"
#include "ledger.h"
#include "output.h"
#include "pyfmt.h"
#include "references.h"
#include "repath.h"
#include "part4_cli.h"
#include "reports_cli.h"
#include "spec_history.h"
#include "spec_lifecycle.h"
#include "text.h"
#include "validate.h"
#include "midigenesis/core/help_request.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace {

using namespace mgledger;

void writeUsage(std::FILE* to) {
    std::fputs("usage: mg_ledger [--root DIR] validate\n"
                         "       mg_ledger [--root DIR] roundtrip IN OUT\n"
                         "       mg_ledger [--root DIR] record ID MANIFEST [--tests REGEX] [--replace]\n"
                         "       mg_ledger [--root DIR] set ID STATE [--blocker T] [--next T] [--divergence T] [--note T]"
                         " [--reopen-owner R]\n"
                         "       mg_ledger [--root DIR] wording ID --note TEXT\n"
                         "       mg_ledger [--root DIR] repath --from OLD --to NEW --note TEXT\n"
                         "       mg_ledger [--root DIR] registration-unchanged --base REV [--head REV]\n"
                         "       mg_ledger [--root DIR] registration-paths\n"
                         "       mg_ledger [--root DIR] lint [--before FILE | --base REV] [--from N] [--no-frozen]\n"
                         "       mg_ledger [--root DIR] extend --round N [--dry-run] [--baseline-rev REV] [--manifest P]"
                         " [--write-manifest | --check-manifest]\n"
                         "       mg_ledger [--root DIR] backlog [--state S | --write | --check] [--out FILE]\n"
                         "       mg_ledger [--root DIR] backlog --recordable [--open-labels LIST] [--json]\n"
                         "       mg_ledger [--root DIR] allocate [--count N] [--apply --name T --slug S --deps LIST"
                         " --scope T --acceptance T --note T [--phase T]]\n"
                         "       mg_ledger [--root DIR] allocate --from-tsv FILE [--apply]\n"
                         "       mg_ledger [--root DIR] amend-acceptance --from-tsv FILE [--apply]\n"
                         "       mg_ledger [--root DIR] note --from-tsv FILE [--apply]\n"
                         "       mg_ledger [--root DIR] respec --from-tsv FILE [--apply]\n"
                         "       mg_ledger [--root DIR] compact --parent REV [--path P] [--keep ID]... [--dry-run]\n"
                         "       mg_ledger [--root DIR] restore ID\n"
                         "       mg_ledger [--root DIR] reference add|relabel|list ...\n", to);
}

int usage(const std::string& why) {
    std::fprintf(stderr, "mg_ledger: %s\n", why.c_str());
    writeUsage(stderr);
    return 2;
}

// MG-4144: true when the line asks for help. premerge and generated-files print pages of their own.
bool asksForHelp(std::vector<std::string> args) {
    if (!mg::takeHelp(args, 0)) return false;
    std::size_t i = 0;
    while (i + 1 < args.size() && args[i] == "--root") i += 2;
    return i >= args.size() || (args[i] != "premerge" && args[i] != "generated-files");
}

int internalError(const std::string& why) {
    std::fprintf(stderr, "mg_ledger: %s (internal error)\n", why.c_str());
    return 1;
}

int cmdValidate(const Paths& paths) {
    std::vector<std::string> errs;
    size_t absent = 0;
    try {
        LoadedLedger l = loadLedger(paths.ledger);
        settlePlanAndLedger(paths, l);
        errs = validateLedger(l.doc, paths, &absent);
    } catch (const PythonError& e) {
        return internalError(e.what());
    }
    for (const auto& e : errs) {
        // print("ERROR", e): "ERROR", " ", e, "\n" are written one after another
        writePiece("ERROR");
        writePiece(" ");
        if (!writePiece(e)) {
            std::fflush(stdout);
            return internalError("UnicodeEncodeError: message cannot be encoded for stdout");
        }
        writePiece("\n");
    }
    writePiece(errs.empty() ? std::string("ledger valid") : std::to_string(errs.size()) + " violation(s)");
    writePiece("\n");
    if (absent) {  // after the verdict line, so "ledger valid" stays the first line of a clean run
        writePiece(absentEvidenceNote(absent));
        writePiece("\n");
    }
    std::fflush(stdout);
    return errs.empty() ? 0 : 1;
}

int cmdRoundtrip(const std::string& in, const std::string& out) {
    try {
        LoadedLedger l = loadLedger(pathFromUtf8(in));
        if (!writeFileBytes(pathFromUtf8(out), serializeLedger(l.doc, l.crlf))) {
            std::fprintf(stderr, "mg_ledger: cannot write %s\n", out.c_str());
            return 1;
        }
    } catch (const PythonError& e) {
        std::fprintf(stderr, "mg_ledger: cannot load %s: %s\n", in.c_str(), e.what());
        return 1;
    }
    return 0;
}

// argparse-like parsing of one sub-command: positionals in order, value options and flags anywhere.
struct Parsed {
    std::vector<std::string> pos;
    std::map<std::string, std::string> opts;
    std::set<std::string> flags;
};

std::optional<Parsed> parseSub(const std::vector<std::string>& rest, const std::set<std::string>& valueOpts,
                               const std::set<std::string>& flagOpts, size_t npos, std::string& why) {
    Parsed p;
    bool onlyPos = false;
    for (size_t i = 0; i < rest.size(); ++i) {
        const std::string& a = rest[i];
        if (!onlyPos && a == "--") {
            onlyPos = true;
            continue;
        }
        if (!onlyPos && a.size() > 1 && a[0] == '-') {
            std::string name = a, val;
            bool hasEq = false;
            size_t eq = a.find('=');
            if (a.rfind("--", 0) == 0 && eq != std::string::npos) {
                name = a.substr(0, eq);
                val = a.substr(eq + 1);
                hasEq = true;
            }
            if (valueOpts.count(name)) {
                if (!hasEq) {
                    if (i + 1 >= rest.size() || (rest[i + 1].size() > 1 && rest[i + 1][0] == '-')) {
                        why = "argument " + name + ": expected one argument";
                        return std::nullopt;
                    }
                    val = rest[++i];
                }
                p.opts[name] = val;
                continue;
            }
            if (flagOpts.count(name) && !hasEq) {
                p.flags.insert(name);
                continue;
            }
            why = "unrecognized arguments: " + a;
            return std::nullopt;
        }
        p.pos.push_back(a);
    }
    if (p.pos.size() != npos) {
        why = p.pos.size() < npos ? "the following arguments are required" : "unrecognized arguments";
        return std::nullopt;
    }
    return p;
}

std::optional<std::string> opt(const Parsed& p, const std::string& k) {
    auto it = p.opts.find(k);
    if (it == p.opts.end()) return std::nullopt;
    return it->second;
}

// argparse type=int
std::optional<long long> intArg(const std::string& s) {
    try {
        return mgledger::pyIntOfString(s);
    } catch (const mgledger::PythonError&) {
        return std::nullopt;
    }
}

// MG-3434: true for a command line that writes the ledger; it takes the ledger's lock before it loads.
bool writesLedger(const std::string& cmd, const std::vector<std::string>& rest) {
    auto has = [&rest](const char* flag) { return std::find(rest.begin(), rest.end(), flag) != rest.end(); };
    if (cmd == "allocate" || cmd == "amend-acceptance" || cmd == "note" || cmd == "respec") return has("--apply");
    if (cmd == "reference") return !rest.empty() && (rest[0] == "add" || rest[0] == "relabel");  // MG-2151
    if (cmd == "extend") return !has("--dry-run") && !has("--write-manifest") && !has("--check-manifest");
    static const std::set<std::string> always = {"record", "set", "wording", "repath", "current", "real"};
    return always.count(cmd) > 0;
}

int runCommand(const std::string& cmd, const std::vector<std::string>& rest, const mgledger::Paths& paths) {
    using namespace mgledger;
    std::string why;
    if (cmd == "record") {
        auto p = parseSub(rest, {"--tests"}, {"--replace"}, 2, why);
        if (!p) return usage("record: " + why);
        RecordArgs a{p->pos[0], p->pos[1], opt(*p, "--tests"), p->flags.count("--replace") > 0};
        return cmdRecord(paths, a);
    }
    if (cmd == "set") {
        auto p = parseSub(rest, {"--blocker", "--next", "--divergence", "--note", "--reopen-owner"}, {}, 2, why);
        if (!p) return usage("set: " + why);
        SetArgs a{p->pos[0], p->pos[1], opt(*p, "--blocker"), opt(*p, "--next"), opt(*p, "--divergence"),
                  opt(*p, "--note"), opt(*p, "--reopen-owner")};
        return cmdSet(paths, a);
    }
    if (cmd == "wording") {
        auto p = parseSub(rest, {"--note"}, {}, 1, why);
        if (!p) return usage("wording: " + why);
        auto note = opt(*p, "--note");
        if (!note) return usage("wording: the following arguments are required: --note");
        return cmdWording(paths, WordingArgs{p->pos[0], *note});
    }
    if (cmd == "repath") {  // chore C39
        auto p = parseSub(rest, {"--from", "--to", "--note"}, {}, 0, why);
        if (!p) return usage("repath: " + why);
        auto from = opt(*p, "--from"), to = opt(*p, "--to"), note = opt(*p, "--note");
        if (!from || !to || !note) return usage("repath: the following arguments are required: --from, --to, --note");
        return cmdRepath(paths, RepathArgs{*from, *to, *note});
    }
    if (cmd == "registration-unchanged") {  // chore C39
        auto p = parseSub(rest, {"--base", "--head"}, {}, 0, why);
        if (!p) return usage("registration-unchanged: " + why);
        auto base = opt(*p, "--base");
        if (!base) return usage("registration-unchanged: the following arguments are required: --base");
        return cmdRegistrationUnchanged(paths, *base, opt(*p, "--head").value_or("HEAD"));
    }
    if (cmd == "registration-paths") {  // MG-1184: read-only print for mg_repo_check round-wording
        if (!rest.empty()) return usage("registration-paths takes no arguments");
        const std::vector<std::string> reg = registrationPaths(paths.root, "HEAD");
        if (reg.empty()) {
            std::fprintf(stderr, "mg_ledger: registration-paths: the list is empty\n");
            return 2;
        }
        for (const auto& r : reg) std::printf("%s\n", r.c_str());
        return 0;
    }
    if (cmd == "lint") {
        auto p = parseSub(rest, {"--before", "--base", "--from"}, {"--no-frozen"}, 0, why);
        if (!p) return usage("lint: " + why);
        if (p->opts.count("--before") && p->opts.count("--base"))
            return usage("lint: argument --base: not allowed with argument --before");
        LintArgs a;
        a.before = opt(*p, "--before");
        if (auto b = opt(*p, "--base")) a.base = *b;
        if (auto f = opt(*p, "--from")) {
            auto n = intArg(*f);
            if (!n) return usage("lint: argument --from: invalid int value");
            a.from = *n;
        }
        a.noFrozen = p->flags.count("--no-frozen") > 0;
        return cmdLint(paths, a);
    }
    if (cmd == "extend") {
        auto p = parseSub(rest, {"--round", "--baseline-rev", "--manifest"},
                          {"--dry-run", "--write-manifest", "--check-manifest"}, 0, why);
        if (!p) return usage("extend: " + why);
        if (p->flags.count("--write-manifest") && p->flags.count("--check-manifest"))
            return usage("extend: argument --check-manifest: not allowed with argument --write-manifest");
        auto r = opt(*p, "--round");
        if (!r) return usage("extend: the following arguments are required: --round");
        auto n = intArg(*r);
        if (!n) return usage("extend: argument --round: invalid int value");
        ExtendArgs a;
        a.round = *n;
        a.dryRun = p->flags.count("--dry-run") > 0;
        if (auto b = opt(*p, "--baseline-rev")) a.baselineRev = *b;
        a.manifest = opt(*p, "--manifest");
        a.writeManifest = p->flags.count("--write-manifest") > 0;
        a.checkManifest = p->flags.count("--check-manifest") > 0;
        return cmdExtend(paths, a);
    }
    if (cmd == "current") {  // MG-870
        auto p = parseSub(rest, {}, {}, 1, why);
        if (!p) return usage("current: " + why);
        return cmdCurrent(paths, p->pos[0]);
    }
    if (cmd == "real") {  // MG-870
        auto p = parseSub(rest, {"--note", "--evidence", "--kind"}, {}, 2, why);
        if (!p) return usage("real: " + why);
        RealArgs a;
        a.id = p->pos[0];
        a.state = p->pos[1];
        a.note = opt(*p, "--note");
        a.evidence = opt(*p, "--evidence");
        if (auto k = opt(*p, "--kind")) a.kind = *k;
        return cmdReal(paths, a);
    }
    if (cmd == "spec-history") return cmdSpecHistory(paths, rest);  // MG-1003
    if (cmd == "spec-lifecycle") return cmdSpecLifecycle(paths, rest);  // MG-1086
    if (cmd == "backlog") return cmdBacklog(paths, rest);    // CR-19
    if (cmd == "allocate") return cmdAllocate(paths, rest);  // CR-19
    if (cmd == "amend-acceptance") return cmdAmendAcceptance(paths, rest);  // chore ledger-batch-amend
    if (cmd == "note") return cmdNote(paths, rest);                          // chore ledger-batch-amend
    if (cmd == "respec") return cmdRespec(paths, rest);
    if (cmd == "compact") return cmdCompact(paths, rest);  // owner decision 97: archived rows (takes its own lock)
    if (cmd == "restore") return cmdRestore(paths, rest);  // owner decision 97: full row back from archived_from
    if (cmd == "reference") return cmdReference(paths, rest);  // MG-2151: references and where their licence labels came from
    if (cmd == "summary") {  // MG-870
        auto p = parseSub(rest, {}, {}, 0, why);
        if (!p) return usage("summary: " + why);
        return cmdSummary(paths);
    }
    return usage("unknown command " + cmd);
}

}  // namespace

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    if (asksForHelp(args)) {
        writeUsage(stdout);
        return 0;
    }
    std::optional<std::filesystem::path> root;
    size_t i = 0;
    while (i < args.size() && args[i].rfind("--", 0) == 0) {
        if (args[i] == "--root" && i + 1 < args.size()) {
            root = mgledger::pathFromUtf8(args[i + 1]);
            i += 2;
        } else {
            return usage("unknown option " + args[i]);
        }
    }
    if (i >= args.size()) return usage("missing command");
    const std::string cmd = args[i];
    std::vector<std::string> rest(args.begin() + static_cast<long>(i) + 1, args.end());
    if (int rc = 0; mgledger::dispatchReportCommand(cmd, rest, root, rc)) return rc;  // MG-839 commands
    if (int rc = 0; mgledger::dispatchPart4Command(cmd, rest, root, rc)) return rc;   // MG-840 commands
    if (cmd == "validate") {
        if (!rest.empty()) return usage("validate takes no arguments");
        auto paths = mgledger::resolvePaths(root);
        if (!paths) return internalError("no repository root (no .git above the working directory); use --root");
        return cmdValidate(*paths);
    }
    if (cmd == "roundtrip") {
        if (rest.size() != 2) return usage("roundtrip needs IN and OUT");
        return cmdRoundtrip(rest[0], rest[1]);
    }
    static const std::set<std::string> kCommands = {"record", "set", "wording", "repath", "registration-unchanged", "registration-paths", "lint", "extend", "current", "real", "summary", "spec-history", "spec-lifecycle", "backlog", "allocate", "amend-acceptance", "note", "respec", "compact", "restore", "reference"};
    if (!kCommands.count(cmd)) return usage("unknown command " + cmd);
    auto paths = mgledger::resolvePaths(root);
    if (!paths) return internalError("no repository root (no .git above the working directory); use --root");
    try {
        if (writesLedger(cmd, rest)) mgledger::holdLedgerLock(paths->ledger);
        return runCommand(cmd, rest, *paths);
    } catch (const mgledger::PythonError& e) {
        std::fflush(stdout);
        return internalError(e.what());
    }
}
