// MG-3727: evidence.contract_options_planted (a planted specs folder: a good line, a missing option, an unknown command,
// a known entry and a stale one) and evidence.contract_options_tree (the repository's specs folder with the known list).
// Usage: mg_evidence_contract_options_test planted | tree SPECS KNOWN
#include "cli.h"
#include "files.h"

#include "../../support/mg_temp_dir.h"

#include <iostream>
#include <string>
#include <vector>

using namespace mgevidence;

namespace {

int failures = 0;
void check(bool good, const std::string& what) {
    if (!good) {
        ++failures;
        std::cerr << "FAIL: " << what << "\n";
    }
}

struct Run { int exit = 0; std::string out, err; };
Run cli(const std::vector<std::string>& w) {
    Run r;
    r.exit = runCli(w, r.out, r.err);
    return r;
}

void put(const fs::path& p, const std::string& s) {
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    check(atomicWrite(p, s), "write " + pathToUtf8(p));
}

void planted(const fs::path& tmp) {
    const fs::path specs = tmp / "specs";
    put(specs / "001-good" / "contracts" / "cli.md",
        "# good\n\nProse names --not-checked here.\n\n```text\nmg_evidence fidelity-run --members m.tsv --members-sha256 X \\\n"
        "    --midigenesis exe [--jobs N] --out-dir d [--overwrite] --json\nmg_evidence --help\n```\n");
    put(specs / "002-missing" / "contracts" / "cli.md", "```sh\n$ mg_evidence fidelity-report --rows r --no-such-option x\n```\n");
    put(specs / "003-unknown" / "contracts" / "cli.md", "~~~\nmg_evidence no-such-command --x\n~~~\n");
    put(specs / "004-plain" / "spec.md", "```\nmg_evidence fidelity-run --ignored\n```\n");  // not a contract

    const Run bad = cli({"contract-options", "--specs", pathToUtf8(specs)});
    check(bad.exit == 5, "a missing option fails the check (exit " + std::to_string(bad.exit) + ")");
    check(bad.err.find("002-missing/contracts/cli.md:2: mg_evidence fidelity-report --no-such-option is not an option of the tool") !=
              std::string::npos,
          "the finding names the contract, the tool, the command and the option: " + bad.err);
    check(bad.err.find("mg_evidence no-such-command is not a command of the tool") != std::string::npos, "an unknown command is a finding");
    check(bad.err.find("001-good") == std::string::npos && bad.err.find("--ignored") == std::string::npos &&
              bad.err.find("--not-checked") == std::string::npos,
          "good lines, prose and non-contract files give no finding");

    const fs::path list = tmp / "known.txt";
    put(list, "# planted\n002-missing/contracts/cli.md\tfidelity-report\t--no-such-option\tplanted history\n"
              "003-unknown/contracts/cli.md\tno-such-command\t-\tplanted history\n"
              "009-gone/contracts/cli.md\tfidelity-run\t--old\tno longer found\n");
    const Run ok = cli({"contract-options", "--specs", pathToUtf8(specs), "--known", pathToUtf8(list), "--json"});
    check(ok.exit == 0, "known findings pass: " + ok.err);
    check(ok.out.find("\"stale\"") != std::string::npos && ok.out.find("009-gone") != std::string::npos &&
              ok.out.find("planted history") != std::string::npos,
          "known entries carry their reason and an unused entry is stale: " + ok.out);

    check(cli({"contract-options"}).exit == 2, "--specs is required (exit 2)");
    check(cli({"contract-options", "--specs", pathToUtf8(tmp / "nowhere")}).exit == 3, "a missing folder is an io error (exit 3)");
    check(cli({"contract-options", "--specs", pathToUtf8(specs), "--known", pathToUtf8(tmp / "none.txt")}).exit == 3,
          "an unreadable known list is an io error (exit 3)");
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    const std::string name = argv[1];
    if (name == "planted" && argc == 2) {
        mgtest::ScopedTempDir tmp("mg_contract_options_");
        if (tmp.path().empty()) return 2;
        planted(tmp.path());
    } else if (name == "tree" && argc == 4) {
        const Run r = cli({"contract-options", "--specs", argv[2], "--known", argv[3]});
        check(r.exit == 0, "the repository's contracts name only options mg_evidence has:\n" + r.err);
        std::cout << r.out;
    } else {
        return 2;
    }
    if (failures == 0) std::cout << "contract_options " << name << ": OK\n";
    return failures == 0 ? 0 : 1;
}
