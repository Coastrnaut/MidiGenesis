// mg_ledger: portable C++20 port of scripts/ledger.py (MG-837, R6-261: `validate` and `roundtrip`).
// ledger.py stays the live tool until the cutover feature R6-264; this program must agree with it byte for byte
// (governance.r6_ledger_cpp_roundtrip, governance.r6_ledger_cpp_validate_diff, governance.r6_ledger_cpp_negative).
//
//   mg_ledger [--root DIR] validate          same stdout and exit code as `python -I scripts/ledger.py validate`
//   mg_ledger [--root DIR] roundtrip IN OUT  load IN and write it unchanged to OUT in ledger.py's writer form
//
// Exit codes: 0 ok / valid, 1 violations or an error where ledger.py raises (nothing on stdout, reason on stderr),
// 2 usage error. Environment: MG_LEDGER_PATH, MG_PLAN_PATH, MG_ID_MAP_PATH as in ledger.py.
#include "ledger.h"
#include "pyfmt.h"
#include "reports_cli.h"
#include "text.h"
#include "validate.h"

#include <cstdio>
#include <optional>
#include <string>
#include <vector>

namespace {

using namespace mgledger;

int usage(const std::string& why) {
    std::fprintf(stderr, "mg_ledger: %s\nusage: mg_ledger [--root DIR] validate\n"
                         "       mg_ledger [--root DIR] roundtrip IN OUT\n", why.c_str());
    return 2;
}

int internalError(const std::string& why) {
    std::fprintf(stderr, "mg_ledger: %s (ledger.py raises here)\n", why.c_str());
    return 1;
}

// One TextIOWrapper.write() of a Python print(): the whole piece is encoded or nothing is written.
bool writePiece(const std::string& utf8) {
    auto enc = encodeStdout(wtf8ToU32(utf8));
    if (!enc) return false;
    std::fwrite(enc->data(), 1, enc->size(), stdout);
    return true;
}

int cmdValidate(const Paths& paths) {
    std::vector<std::string> errs;
    try {
        LoadedLedger l = loadLedger(paths.ledger);
        errs = validateLedger(l.doc, paths);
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

}  // namespace

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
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
    return usage("unknown command " + cmd);
}
